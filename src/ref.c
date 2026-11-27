#include "gitport/ref.h"
#include "internal/buf.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *gp_ref_strdup(const char *s) {
    size_t n;
    char *copy;
    if (!s) return NULL;
    n = strlen(s);
    copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

GP_API void gp_ref_free(gp_ref *ref) {
    if (!ref) return;
    free(ref->name);
    free(ref->symref_target);
    memset(ref, 0, sizeof(*ref));
}

GP_API void gp_ref_list_free(char **names, size_t count) {
    size_t i;
    if (!names) return;
    for (i = 0; i < count; i++) {
        free(names[i]);
    }
    free(names);
}

static gp_error_t gp_ref_lookup_packed(const gp_repo *repo, const char *name, gp_oid *out_oid) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    const char *p, *end;
    gp_error_t err;

    err = gp_path_join(&path, repo->git_dir, "packed-refs");
    if (err != GP_OK) goto cleanup;

    if (!gp_fs_is_file(path.data)) {
        err = GP_ERR_NOT_FOUND;
        goto cleanup;
    }

    err = gp_fs_read_file(path.data, &content);
    if (err != GP_OK) goto cleanup;

    p = content.data;
    end = content.data + content.len;
    err = GP_ERR_NOT_FOUND;

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        const char *line_end = nl ? nl : end;
        size_t line_len;

        if (line_end > p && *(line_end - 1) == '\r') line_end--;
        line_len = (size_t)(line_end - p);

        if (line_len > 41 && p[0] != '#' && p[0] != '^' && p[40] == ' ') {
            size_t ref_len = line_len - 41;
            if (ref_len == strlen(name) && memcmp(p + 41, name, ref_len) == 0) {
                char hex[41];
                memcpy(hex, p, 40);
                hex[40] = '\0';
                err = gp_oid_from_hex(out_oid, hex);
                break;
            }
        }
        p = nl ? nl + 1 : end;
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

GP_API gp_error_t gp_ref_lookup(const gp_repo *repo, const char *name, gp_ref *out) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_lookup arguments");
    }
    memset(out, 0, sizeof(*out));

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_file(path.data)) {
        size_t len;
        err = gp_fs_read_file(path.data, &content);
        if (err != GP_OK) goto cleanup;

        len = content.len;
        while (len > 0 && (content.data[len - 1] == '\n' ||
                           content.data[len - 1] == '\r' ||
                           content.data[len - 1] == ' ')) {
            content.data[--len] = '\0';
        }

        out->name = gp_ref_strdup(name);
        if (!out->name) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying ref name");
            goto cleanup;
        }

        if (len >= 5 && memcmp(content.data, "ref:", 4) == 0) {
            const char *t = content.data + 4;
            while (*t == ' ' || *t == '\t') t++;
            out->type = GP_REF_SYMBOLIC;
            out->symref_target = gp_ref_strdup(t);
            if (!out->symref_target) {
                gp_ref_free(out);
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying symref target");
                goto cleanup;
            }
            err = GP_OK;
        } else if (len == 40) {
            out->type = GP_REF_DIRECT;
            err = gp_oid_from_hex(&out->oid, content.data);
            if (err != GP_OK) {
                gp_ref_free(out);
                goto cleanup;
            }
        } else {
            gp_ref_free(out);
            err = gp_set_error(GP_ERR_CORRUPT, "corrupt ref '%s'", name);
        }
        goto cleanup;
    }

    /* Fall back to packed-refs */
    err = gp_ref_lookup_packed(repo, name, &out->oid);
    if (err == GP_OK) {
        out->name = gp_ref_strdup(name);
        if (!out->name) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying packed ref name");
            goto cleanup;
        }
        out->type = GP_REF_DIRECT;
    } else if (err == GP_ERR_NOT_FOUND) {
        err = gp_set_error(GP_ERR_NOT_FOUND, "reference not found: %s", name);
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

GP_API gp_error_t gp_ref_resolve(const gp_repo *repo, const char *name, gp_oid *out_oid) {
    gp_buf current = GP_BUF_INIT;
    gp_error_t err;
    int depth;

    if (!repo || !name || !out_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_resolve arguments");
    }

    err = gp_buf_puts(&current, name);
    if (err != GP_OK) return err;

    for (depth = 0; depth < 16; depth++) {
        gp_ref ref;
        err = gp_ref_lookup(repo, current.data, &ref);
        if (err != GP_OK) {
            gp_buf_free(&current);
            return err;
        }
        if (ref.type == GP_REF_DIRECT) {
            *out_oid = ref.oid;
            gp_ref_free(&ref);
            gp_buf_free(&current);
            return GP_OK;
        }
        gp_buf_clear(&current);
        err = gp_buf_puts(&current, ref.symref_target);
        gp_ref_free(&ref);
        if (err != GP_OK) {
            gp_buf_free(&current);
            return err;
        }
    }

    gp_buf_free(&current);
    return gp_set_error(GP_ERR_CORRUPT, "symbolic ref loop detected for '%s'", name);
}

/* Peel annotated tags to reach the underlying commit */
static gp_error_t gp_peel_to_commit(const gp_repo *repo, gp_oid *oid) {
    int depth;
    for (depth = 0; depth < 16; depth++) {
        gp_raw_object raw;
        gp_error_t err = gp_odb_read(repo->objects_dir, oid, &raw);
        if (err != GP_OK) return err;

        if (raw.type == GP_OBJ_COMMIT) {
            gp_raw_object_free(&raw);
            return GP_OK;
        }
        if (raw.type == GP_OBJ_TAG) {
            gp_tag_obj tag;
            err = gp_tag_parse(raw.data, raw.size, &tag);
            gp_raw_object_free(&raw);
            if (err != GP_OK) return err;
            *oid = tag.target;
            gp_tag_free(&tag);
            continue;
        }
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a commit or tag");
    }
    return gp_set_error(GP_ERR_CORRUPT, "tag peeling loop detected");
}

static gp_error_t gp_step_parent(const gp_repo *repo, gp_oid *oid, size_t parent_index) {
    gp_raw_object raw;
    gp_commit_obj commit;
    gp_error_t err;

    err = gp_peel_to_commit(repo, oid);
    if (err != GP_OK) return err;

    err = gp_odb_read(repo->objects_dir, oid, &raw);
    if (err != GP_OK) return err;

    err = gp_commit_parse(raw.data, raw.size, &commit);
    gp_raw_object_free(&raw);
    if (err != GP_OK) return err;

    if (parent_index >= commit.parent_count) {
        gp_commit_free(&commit);
        return gp_set_error(GP_ERR_NOT_FOUND, "commit has no parent #%zu", parent_index + 1);
    }

    *oid = commit.parents[parent_index];
    gp_commit_free(&commit);
    return GP_OK;
}

GP_API gp_error_t gp_ref_dwim(const gp_repo *repo, const char *spec, gp_oid *out_oid) {
    const char *suffix;
    gp_buf base = GP_BUF_INIT;
    gp_buf candidate = GP_BUF_INIT;
    gp_oid oid;
    gp_error_t err;

    if (!repo || !spec || spec[0] == '\0' || !out_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_dwim arguments");
    }

    /* Split base from ~N / ^ suffixes */
    suffix = spec;
    while (*suffix && *suffix != '~' && *suffix != '^') {
        suffix++;
    }

    err = gp_buf_put(&base, spec, (size_t)(suffix - spec));
    if (err != GP_OK) goto cleanup;

    /* 1. Direct 40-hex OID */
    if (base.len == 40 && gp_oid_from_hex(&oid, base.data) == GP_OK) {
        err = GP_OK;
    } else {
        /* 2. Try standard Git ref lookup order */
        static const char *const prefixes[] = {
            "",
            "refs/",
            "refs/tags/",
            "refs/heads/",
            "refs/remotes/"
        };
        size_t i;
        err = GP_ERR_NOT_FOUND;
        for (i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i++) {
            gp_buf_clear(&candidate);
            err = gp_buf_printf(&candidate, "%s%s", prefixes[i], base.data);
            if (err != GP_OK) goto cleanup;
            if (gp_ref_resolve(repo, candidate.data, &oid) == GP_OK) {
                err = GP_OK;
                break;
            }
            err = GP_ERR_NOT_FOUND;
        }
    }

    if (err != GP_OK) {
        err = gp_set_error(GP_ERR_NOT_FOUND, "cannot resolve revision '%s'", spec);
        goto cleanup;
    }

    /* Apply ~N and ^ parent modifiers */
    while (*suffix) {
        if (*suffix == '~') {
            unsigned long steps = 1;
            suffix++;
            if (*suffix >= '0' && *suffix <= '9') {
                char *endptr = NULL;
                steps = strtoul(suffix, &endptr, 10);
                suffix = endptr;
            }
            while (steps-- > 0) {
                err = gp_step_parent(repo, &oid, 0);
                if (err != GP_OK) goto cleanup;
            }
        } else if (*suffix == '^') {
            unsigned long pnum = 1;
            suffix++;
            if (*suffix >= '0' && *suffix <= '9') {
                char *endptr = NULL;
                pnum = strtoul(suffix, &endptr, 10);
                suffix = endptr;
            }
            if (pnum == 0) {
                err = gp_peel_to_commit(repo, &oid);
                if (err != GP_OK) goto cleanup;
            } else {
                err = gp_step_parent(repo, &oid, (size_t)(pnum - 1));
                if (err != GP_OK) goto cleanup;
            }
        } else {
            err = gp_set_error(GP_ERR_INVALID_ARG, "invalid revision suffix in '%s'", spec);
            goto cleanup;
        }
    }

    *out_oid = oid;
    err = GP_OK;

cleanup:
    gp_buf_free(&base);
    gp_buf_free(&candidate);
    return err;
}

static gp_error_t gp_append_reflog(
    const gp_repo      *repo,
    const char         *ref_name,
    const gp_oid       *old_oid,
    const gp_oid       *new_oid,
    const char         *msg,
    const gp_signature *sig
) {
    gp_buf logs_dir = GP_BUF_INIT;
    gp_buf log_path = GP_BUF_INIT;
    gp_buf dir = GP_BUF_INIT;
    gp_buf line = GP_BUF_INIT;
    char old_hex[GP_OID_HEX_SIZE];
    char new_hex[GP_OID_HEX_SIZE];
    const char *name = (sig && sig->name) ? sig->name : "gitport";
    const char *email = (sig && sig->email) ? sig->email : "gitport@localhost";
    int64_t ts = (sig && sig->time != 0) ? sig->time : gp_time_now_utc();
    int32_t tz = sig ? sig->tz_offset_minutes : 0;
    char sign = '+';
    int hh, mm;
    FILE *fp = NULL;
    gp_error_t err;

    if (tz < 0) {
        sign = '-';
        tz = -tz;
    }
    hh = (int)(tz / 60);
    mm = (int)(tz % 60);

    gp_oid_to_hex(old_oid, old_hex);
    gp_oid_to_hex(new_oid, new_hex);

    err = gp_path_join(&logs_dir, repo->git_dir, "logs");
    if (err != GP_OK) goto cleanup;
    err = gp_path_join(&log_path, logs_dir.data, ref_name);
    if (err != GP_OK) goto cleanup;
    err = gp_path_dirname(&dir, log_path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_fs_mkdir_p(dir.data);
    if (err != GP_OK) goto cleanup;

    err = gp_buf_printf(&line, "%s %s %s <%s> %lld %c%02d%02d\t%s\n",
                        old_hex, new_hex, name, email, (long long)ts, sign, hh, mm, msg);
    if (err != GP_OK) goto cleanup;

    fp = fopen(log_path.data, "ab");
    if (!fp) {
        err = gp_set_error(GP_ERR_IO, "cannot open reflog %s", log_path.data);
        goto cleanup;
    }
    if (fwrite(line.data, 1, line.len, fp) != line.len) {
        fclose(fp);
        err = gp_set_error(GP_ERR_IO, "failed writing reflog %s", log_path.data);
        goto cleanup;
    }
    fclose(fp);
    err = GP_OK;

cleanup:
    gp_buf_free(&logs_dir);
    gp_buf_free(&log_path);
    gp_buf_free(&dir);
    gp_buf_free(&line);
    return err;
}

GP_API gp_error_t gp_ref_write_direct(
    const gp_repo      *repo,
    const char         *name,
    const gp_oid       *oid,
    const char         *reflog_msg,
    const gp_signature *sig
) {
    gp_buf path = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    gp_oid old_oid;
    char hex_line[GP_OID_HEX_SIZE + 1];
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_write_direct arguments");
    }

    memset(&old_oid, 0, sizeof(old_oid));
    (void)gp_ref_resolve(repo, name, &old_oid);

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;

    gp_oid_to_hex(oid, hex_line);
    hex_line[40] = '\n';
    hex_line[41] = '\0';

    err = gp_lockfile_acquire(&lock, path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, hex_line, 41);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);
    if (err != GP_OK) goto cleanup;

    if (reflog_msg) {
        err = gp_append_reflog(repo, name, &old_oid, oid, reflog_msg, sig);
    }

cleanup:
    gp_buf_free(&path);
    return err;
}

GP_API gp_error_t gp_ref_write_symbolic(
    const gp_repo *repo,
    const char    *name,
    const char    *target
) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !target || target[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_write_symbolic arguments");
    }

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_printf(&content, "ref: %s\n", target);
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_acquire(&lock, path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, content.data, content.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

GP_API gp_error_t gp_ref_delete(const gp_repo *repo, const char *name) {
    gp_buf path = GP_BUF_INIT;
    gp_buf packed_path = GP_BUF_INIT;
    gp_buf packed_in = GP_BUF_INIT;
    gp_buf packed_out = GP_BUF_INIT;
    bool deleted = false;
    gp_error_t err = GP_OK;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_delete arguments");
    }

    err = gp_path_join(&path, repo->git_dir, name);
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_file(path.data)) {
        err = gp_fs_remove(path.data);
        if (err != GP_OK) goto cleanup;
        deleted = true;
    }

    /* Also remove from packed-refs if present */
    err = gp_path_join(&packed_path, repo->git_dir, "packed-refs");
    if (err != GP_OK) goto cleanup;

    if (gp_fs_is_file(packed_path.data)) {
        bool found_in_packed = false;
        bool skip_peeled = false;
        const char *p, *end;

        err = gp_fs_read_file(packed_path.data, &packed_in);
        if (err != GP_OK) goto cleanup;

        p = packed_in.data;
        end = packed_in.data + packed_in.len;
        while (p < end) {
            const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
            const char *line_end = nl ? nl : end;
            size_t line_len = (size_t)(line_end - p);
            size_t trimmed_len = line_len;
            if (trimmed_len > 0 && p[trimmed_len - 1] == '\r') trimmed_len--;

            if (skip_peeled && trimmed_len > 0 && p[0] == '^') {
                skip_peeled = false;
                p = nl ? nl + 1 : end;
                continue;
            }
            skip_peeled = false;

            if (trimmed_len > 41 && p[0] != '#' && p[0] != '^' && p[40] == ' ') {
                size_t rlen = trimmed_len - 41;
                if (rlen == strlen(name) && memcmp(p + 41, name, rlen) == 0) {
                    found_in_packed = true;
                    skip_peeled = true;
                    p = nl ? nl + 1 : end;
                    continue;
                }
            }

            err = gp_buf_put(&packed_out, p, nl ? (size_t)(nl - p + 1) : line_len);
            if (err != GP_OK) goto cleanup;
            p = nl ? nl + 1 : end;
        }

        if (found_in_packed) {
            gp_lockfile lock = GP_LOCKFILE_INIT;
            err = gp_lockfile_acquire(&lock, packed_path.data);
            if (err != GP_OK) goto cleanup;
            err = gp_lockfile_write(&lock, packed_out.data ? packed_out.data : "", packed_out.len);
            if (err != GP_OK) {
                gp_lockfile_rollback(&lock);
                goto cleanup;
            }
            err = gp_lockfile_commit(&lock);
            if (err != GP_OK) goto cleanup;
            deleted = true;
        }
    }

    err = deleted ? GP_OK : gp_set_error(GP_ERR_NOT_FOUND, "reference not found: %s", name);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&packed_path);
    gp_buf_free(&packed_in);
    gp_buf_free(&packed_out);
    return err;
}

/* --- Reference Listing --- */

typedef struct gp_ref_list_ctx {
    char **items;
    size_t count;
    size_t cap;
    const char *prefix;
    size_t prefix_len;
} gp_ref_list_ctx;

static gp_error_t gp_ref_list_add_unique(gp_ref_list_ctx *ctx, const char *name) {
    size_t i;
    if (ctx->prefix_len > 0 && strncmp(name, ctx->prefix, ctx->prefix_len) != 0) {
        return GP_OK;
    }
    for (i = 0; i < ctx->count; i++) {
        if (strcmp(ctx->items[i], name) == 0) return GP_OK;
    }
    if (ctx->count == ctx->cap) {
        size_t new_cap = ctx->cap ? ctx->cap * 2 : 16;
        char **tmp = (char **)realloc(ctx->items, new_cap * sizeof(char *));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory listing refs");
        ctx->items = tmp;
        ctx->cap = new_cap;
    }
    ctx->items[ctx->count] = gp_ref_strdup(name);
    if (!ctx->items[ctx->count]) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying ref name");
    }
    ctx->count++;
    return GP_OK;
}

typedef struct gp_walk_refs_state {
    gp_ref_list_ctx *list;
    const char      *fs_dir;
    const char      *ref_prefix;
} gp_walk_refs_state;

static gp_error_t gp_walk_refs_dir(gp_ref_list_ctx *list, const char *fs_dir, const char *ref_prefix);

static gp_error_t gp_walk_refs_cb(const char *name, bool is_dir, void *payload) {
    gp_walk_refs_state *st = (gp_walk_refs_state *)payload;
    gp_buf child_fs = GP_BUF_INIT;
    gp_buf child_ref = GP_BUF_INIT;
    gp_error_t err;

    /* Skip lockfiles */
    size_t nlen = strlen(name);
    if (nlen > 5 && strcmp(name + nlen - 5, ".lock") == 0) {
        return GP_OK;
    }

    err = gp_path_join(&child_fs, st->fs_dir, name);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_printf(&child_ref, "%s/%s", st->ref_prefix, name);
    if (err != GP_OK) goto cleanup;

    if (is_dir) {
        err = gp_walk_refs_dir(st->list, child_fs.data, child_ref.data);
    } else {
        err = gp_ref_list_add_unique(st->list, child_ref.data);
    }

cleanup:
    gp_buf_free(&child_fs);
    gp_buf_free(&child_ref);
    return err;
}

static gp_error_t gp_walk_refs_dir(gp_ref_list_ctx *list, const char *fs_dir, const char *ref_prefix) {
    gp_walk_refs_state st;
    if (!gp_fs_is_dir(fs_dir)) return GP_OK;
    st.list = list;
    st.fs_dir = fs_dir;
    st.ref_prefix = ref_prefix;
    return gp_fs_listdir(fs_dir, gp_walk_refs_cb, &st);
}

static int gp_str_ptr_cmp(const void *a, const void *b) {
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

GP_API gp_error_t gp_ref_list(
    const gp_repo *repo,
    const char    *prefix,
    char        ***out_names,
    size_t        *out_count
) {
    gp_ref_list_ctx ctx;
    gp_buf refs_dir = GP_BUF_INIT;
    gp_buf packed_path = GP_BUF_INIT;
    gp_buf packed_content = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !out_names || !out_count) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ref_list arguments");
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.prefix = prefix ? prefix : "refs/";
    ctx.prefix_len = strlen(ctx.prefix);

    /* 1. Walk loose refs under <git_dir>/refs */
    err = gp_path_join(&refs_dir, repo->git_dir, "refs");
    if (err != GP_OK) goto fail;
    err = gp_walk_refs_dir(&ctx, refs_dir.data, "refs");
    if (err != GP_OK) goto fail;

    /* 2. Scan packed-refs */
    err = gp_path_join(&packed_path, repo->git_dir, "packed-refs");
    if (err != GP_OK) goto fail;
    if (gp_fs_is_file(packed_path.data)) {
        const char *p, *end;
        err = gp_fs_read_file(packed_path.data, &packed_content);
        if (err != GP_OK) goto fail;

        p = packed_content.data;
        end = packed_content.data + packed_content.len;
        while (p < end) {
            const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
            const char *line_end = nl ? nl : end;
            size_t line_len;
            if (line_end > p && *(line_end - 1) == '\r') line_end--;
            line_len = (size_t)(line_end - p);
            if (line_len > 41 && p[0] != '#' && p[0] != '^' && p[40] == ' ') {
                gp_buf rname = GP_BUF_INIT;
                err = gp_buf_put(&rname, p + 41, line_len - 41);
                if (err == GP_OK) err = gp_ref_list_add_unique(&ctx, rname.data);
                gp_buf_free(&rname);
                if (err != GP_OK) goto fail;
            }
            p = nl ? nl + 1 : end;
        }
    }

    if (ctx.count > 1) {
        qsort(ctx.items, ctx.count, sizeof(char *), gp_str_ptr_cmp);
    }

    gp_buf_free(&refs_dir);
    gp_buf_free(&packed_path);
    gp_buf_free(&packed_content);
    *out_names = ctx.items;
    *out_count = ctx.count;
    return GP_OK;

fail:
    gp_ref_list_free(ctx.items, ctx.count);
    gp_buf_free(&refs_dir);
    gp_buf_free(&packed_path);
    gp_buf_free(&packed_content);
    return err;
}
