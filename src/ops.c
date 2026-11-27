#include "gitport/ops.h"
#include "gitport/config.h"
#include "gitport/index.h"
#include "gitport/ref.h"
#include "internal/buf.h"
#include "internal/ignore.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"

#include <stdlib.h>
#include <string.h>

static gp_error_t gp_stage_single_file(const gp_repo *repo, gp_index *idx, const char *rel_path) {
    gp_buf abs_path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_stat_info st;
    gp_oid blob_oid;
    gp_index_entry entry;
    gp_error_t err;

    err = gp_path_join(&abs_path, repo->workdir, rel_path);
    if (err != GP_OK) goto cleanup;

    err = gp_fs_stat(abs_path.data, &st);
    if (err == GP_ERR_NOT_FOUND) {
        /* File deleted in workdir -> stage removal if tracked */
        err = gp_index_remove(idx, rel_path);
        goto cleanup;
    }
    if (err != GP_OK) goto cleanup;

    if (!st.is_file) {
        err = GP_OK;
        goto cleanup;
    }

    err = gp_fs_read_file(abs_path.data, &content);
    if (err != GP_OK) goto cleanup;

    err = gp_odb_write(repo->objects_dir, GP_OBJ_BLOB, content.data, content.len, &blob_oid);
    if (err != GP_OK) goto cleanup;

    memset(&entry, 0, sizeof(entry));
    entry.ctime_sec  = (uint32_t)st.ctime_sec;
    entry.ctime_nsec = st.ctime_nsec;
    entry.mtime_sec  = (uint32_t)st.mtime_sec;
    entry.mtime_nsec = st.mtime_nsec;
    entry.dev        = st.dev;
    entry.ino        = st.ino;
    entry.mode       = st.is_exec ? GP_MODE_EXEC : GP_MODE_BLOB;
    entry.uid        = st.uid;
    entry.gid        = st.gid;
    entry.file_size  = (uint32_t)st.size;
    entry.oid        = blob_oid;
    entry.flags      = 0;
    entry.path       = (char *)rel_path;

    err = gp_index_add_entry(idx, &entry);

cleanup:
    gp_buf_free(&abs_path);
    gp_buf_free(&content);
    return err;
}

typedef struct gp_add_walk_ctx {
    const gp_repo        *repo;
    gp_index             *idx;
    const gp_ignore_list *ignores;
    const char           *rel_prefix;
} gp_add_walk_ctx;

static gp_error_t gp_add_walk_dir(gp_add_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix);

static gp_error_t gp_add_walk_cb(const char *name, bool is_dir, void *payload) {
    gp_add_walk_ctx *ctx = (gp_add_walk_ctx *)payload;
    gp_buf rel = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (strcmp(name, ".git") == 0) return GP_OK;

    if (ctx->rel_prefix && ctx->rel_prefix[0] != '\0') {
        err = gp_buf_printf(&rel, "%s/%s", ctx->rel_prefix, name);
    } else {
        err = gp_buf_puts(&rel, name);
    }
    if (err != GP_OK) goto cleanup;

    if (gp_ignore_match(ctx->ignores, rel.data, is_dir)) {
        goto cleanup;
    }

    if (is_dir) {
        err = gp_path_join(&abs_path, ctx->repo->workdir, rel.data);
        if (err == GP_OK) {
            err = gp_add_walk_dir(ctx, abs_path.data, rel.data);
        }
    } else {
        err = gp_stage_single_file(ctx->repo, ctx->idx, rel.data);
    }

cleanup:
    gp_buf_free(&rel);
    gp_buf_free(&abs_path);
    return err;
}

static gp_error_t gp_add_walk_dir(gp_add_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix) {
    gp_add_walk_ctx sub = *ctx;
    sub.rel_prefix = rel_prefix;
    return gp_fs_listdir(abs_dir, gp_add_walk_cb, &sub);
}

GP_API gp_error_t gp_add(const gp_repo *repo, const char *rel_path) {
    gp_index idx;
    gp_ignore_list ignores;
    gp_buf norm = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (!repo || !rel_path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_add arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot stage files in a bare repository");
    }

    gp_index_init(&idx);
    gp_ignore_init(&ignores);

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_ignore_load_repo(repo, &ignores);
    if (err != GP_OK) goto cleanup;

    if (rel_path[0] == '\0' || strcmp(rel_path, ".") == 0) {
        /* Stage all non-ignored files + remove deleted tracked files */
        size_t i;
        gp_add_walk_ctx wctx;

        for (i = 0; i < idx.count; ) {
            gp_buf fp = GP_BUF_INIT;
            bool exists = false;
            if (gp_path_join(&fp, repo->workdir, idx.entries[i].path) == GP_OK) {
                exists = gp_fs_exists(fp.data);
            }
            gp_buf_free(&fp);
            if (!exists) {
                gp_index_remove(&idx, idx.entries[i].path);
            } else {
                i++;
            }
        }

        wctx.repo = repo;
        wctx.idx = &idx;
        wctx.ignores = &ignores;
        wctx.rel_prefix = "";
        err = gp_add_walk_dir(&wctx, repo->workdir, "");
    } else {
        err = gp_path_normalize(&norm, rel_path);
        if (err != GP_OK) goto cleanup;

        /* Strip leading "./" or "/" if any */
        {
            const char *clean = norm.data;
            if (strncmp(clean, "./", 2) == 0) clean += 2;
            while (*clean == '/') clean++;

            err = gp_path_join(&abs_path, repo->workdir, clean);
            if (err != GP_OK) goto cleanup;

            if (gp_fs_is_dir(abs_path.data)) {
                gp_add_walk_ctx wctx;
                wctx.repo = repo;
                wctx.idx = &idx;
                wctx.ignores = &ignores;
                wctx.rel_prefix = clean;
                err = gp_add_walk_dir(&wctx, abs_path.data, clean);
            } else {
                err = gp_stage_single_file(repo, &idx, clean);
            }
        }
    }

    if (err == GP_OK) {
        err = gp_index_write(repo, &idx);
    }

cleanup:
    gp_index_free(&idx);
    gp_ignore_free(&ignores);
    gp_buf_free(&norm);
    gp_buf_free(&abs_path);
    return err;
}

GP_API gp_error_t gp_remove(const gp_repo *repo, const char *rel_path, bool remove_from_workdir) {
    gp_index idx;
    gp_buf norm = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !rel_path || rel_path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_remove arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot remove files from a bare repository");
    }

    gp_index_init(&idx);
    err = gp_path_normalize(&norm, rel_path);
    if (err != GP_OK) goto cleanup;

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_index_remove(&idx, norm.data);
    if (err != GP_OK) goto cleanup;

    err = gp_index_write(repo, &idx);
    if (err != GP_OK) goto cleanup;

    if (remove_from_workdir) {
        err = gp_path_join(&abs_path, repo->workdir, norm.data);
        if (err == GP_OK && gp_fs_exists(abs_path.data)) {
            err = gp_fs_remove(abs_path.data);
        }
    }

cleanup:
    gp_index_free(&idx);
    gp_buf_free(&norm);
    gp_buf_free(&abs_path);
    return err;
}

static gp_error_t gp_resolve_sig(
    const gp_repo      *repo,
    const gp_signature *in_sig,
    gp_config          *cfg_cache,
    bool               *cfg_loaded,
    gp_signature       *out_sig
) {
    memset(out_sig, 0, sizeof(*out_sig));
    if (in_sig && in_sig->name && in_sig->email) {
        out_sig->name = in_sig->name;
        out_sig->email = in_sig->email;
        out_sig->time = (in_sig->time != 0) ? in_sig->time : gp_time_now_utc();
        out_sig->tz_offset_minutes = in_sig->tz_offset_minutes;
        return GP_OK;
    }

    if (!*cfg_loaded) {
        gp_config_init(cfg_cache);
        (void)gp_repo_load_config(repo, cfg_cache);
        *cfg_loaded = true;
    }

    {
        const char *name = (in_sig && in_sig->name) ? in_sig->name
                         : gp_config_get(cfg_cache, "user", NULL, "name");
        const char *email = (in_sig && in_sig->email) ? in_sig->email
                          : gp_config_get(cfg_cache, "user", NULL, "email");
        if (!name || !email) {
            return gp_set_error(GP_ERR_INVALID_ARG,
                                "author/committer name and email not provided and not found in .git/config");
        }
        out_sig->name = (char *)name;
        out_sig->email = (char *)email;
        out_sig->time = (in_sig && in_sig->time != 0) ? in_sig->time : gp_time_now_utc();
        out_sig->tz_offset_minutes = in_sig ? in_sig->tz_offset_minutes : 0;
        return GP_OK;
    }
}

GP_API gp_error_t gp_commit(
    const gp_repo      *repo,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_oid             *out_commit_oid
) {
    gp_index idx;
    gp_config cfg;
    bool cfg_loaded = false;
    gp_oid tree_oid, parent_oid, commit_oid;
    bool has_parent = false;
    gp_commit_obj commit_obj;
    uint8_t *raw = NULL;
    size_t raw_len = 0;
    gp_ref head_ref;
    gp_buf reflog_msg = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !message || message[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_commit arguments");
    }

    gp_index_init(&idx);
    gp_config_init(&cfg);
    memset(&head_ref, 0, sizeof(head_ref));
    memset(&commit_obj, 0, sizeof(commit_obj));

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_index_write_tree(repo, &idx, &tree_oid);
    if (err != GP_OK) goto cleanup;

    if (gp_ref_resolve(repo, "HEAD", &parent_oid) == GP_OK) {
        has_parent = true;
    }

    commit_obj.tree = tree_oid;
    if (has_parent) {
        commit_obj.parents = &parent_oid;
        commit_obj.parent_count = 1;
    }

    err = gp_resolve_sig(repo, author, &cfg, &cfg_loaded, &commit_obj.author);
    if (err != GP_OK) goto cleanup;
    err = gp_resolve_sig(repo, committer ? committer : author, &cfg, &cfg_loaded, &commit_obj.committer);
    if (err != GP_OK) goto cleanup;

    /* Ensure trailing newline on commit message (Git convention) */
    {
        gp_buf msg_buf = GP_BUF_INIT;
        size_t mlen = strlen(message);
        err = gp_buf_put(&msg_buf, message, mlen);
        if (err == GP_OK && message[mlen - 1] != '\n') {
            err = gp_buf_putc(&msg_buf, '\n');
        }
        if (err != GP_OK) {
            gp_buf_free(&msg_buf);
            goto cleanup;
        }
        commit_obj.message = msg_buf.data;
        err = gp_commit_serialize(&commit_obj, &raw, &raw_len);
        gp_buf_free(&msg_buf);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_odb_write(repo->objects_dir, GP_OBJ_COMMIT, raw, raw_len, &commit_oid);
    if (err != GP_OK) goto cleanup;

    /* Format one-line reflog summary */
    {
        const char *nl = strchr(message, '\n');
        size_t flen = nl ? (size_t)(nl - message) : strlen(message);
        err = gp_buf_puts(&reflog_msg, has_parent ? "commit: " : "commit (initial): ");
        if (err == GP_OK) err = gp_buf_put(&reflog_msg, message, flen);
        if (err != GP_OK) goto cleanup;
    }

    /* Update target branch if HEAD is symbolic, else update detached HEAD */
    err = gp_ref_lookup(repo, "HEAD", &head_ref);
    if (err != GP_OK) goto cleanup;

    if (head_ref.type == GP_REF_SYMBOLIC) {
        err = gp_ref_write_direct(repo, head_ref.symref_target, &commit_oid,
                                  reflog_msg.data, &commit_obj.committer);
    } else {
        err = gp_ref_write_direct(repo, "HEAD", &commit_oid,
                                  reflog_msg.data, &commit_obj.committer);
    }
    if (err != GP_OK) goto cleanup;

    if (out_commit_oid) *out_commit_oid = commit_oid;

cleanup:
    free(raw);
    gp_ref_free(&head_ref);
    gp_buf_free(&reflog_msg);
    gp_index_free(&idx);
    if (cfg_loaded) gp_config_free(&cfg);
    return err;
}

/* ============================================================================
 * Commit History Walker (gp_log)
 * ============================================================================ */

typedef struct gp_oid_set {
    gp_oid *items;
    size_t  count;
    size_t  cap;
} gp_oid_set;

static bool gp_oid_set_contains(const gp_oid_set *set, const gp_oid *oid) {
    size_t i;
    for (i = 0; i < set->count; i++) {
        if (gp_oid_equal(&set->items[i], oid)) return true;
    }
    return false;
}

static gp_error_t gp_oid_set_add(gp_oid_set *set, const gp_oid *oid) {
    if (gp_oid_set_contains(set, oid)) return GP_OK;
    if (set->count == set->cap) {
        size_t new_cap = set->cap ? set->cap * 2 : 32;
        gp_oid *tmp = (gp_oid *)realloc(set->items, new_cap * sizeof(gp_oid));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing oid set");
        set->items = tmp;
        set->cap = new_cap;
    }
    set->items[set->count++] = *oid;
    return GP_OK;
}

typedef struct gp_log_node {
    gp_oid        oid;
    gp_commit_obj commit;
} gp_log_node;

GP_API void gp_log_list_free(gp_log_list *list) {
    size_t i;
    if (!list) return;
    for (i = 0; i < list->count; i++) {
        gp_commit_free(&list->entries[i].commit);
    }
    free(list->entries);
    list->entries = NULL;
    list->count = 0;
    list->cap = 0;
}

static gp_error_t gp_log_load_commit(const gp_repo *repo, const gp_oid *oid, gp_commit_obj *out) {
    gp_raw_object raw;
    gp_error_t err = gp_odb_read(repo->objects_dir, oid, &raw);
    if (err != GP_OK) return err;
    if (raw.type != GP_OBJ_COMMIT) {
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a commit");
    }
    err = gp_commit_parse(raw.data, raw.size, out);
    gp_raw_object_free(&raw);
    return err;
}

GP_API gp_error_t gp_log(
    const gp_repo *repo,
    const char    *start_rev,
    size_t         max_count,
    gp_log_list   *out
) {
    gp_oid start_oid;
    gp_oid_set seen = { NULL, 0, 0 };
    gp_log_node *frontier = NULL;
    size_t f_count = 0, f_cap = 0;
    gp_error_t err = GP_OK;
    size_t i;

    if (!repo || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_log arguments");
    }
    memset(out, 0, sizeof(*out));

    err = gp_ref_dwim(repo, start_rev ? start_rev : "HEAD", &start_oid);
    if (err != GP_OK) return err;

    /* Peel tag if start_rev resolved to an annotated tag */
    {
        gp_raw_object raw;
        int depth;
        for (depth = 0; depth < 8; depth++) {
            err = gp_odb_read(repo->objects_dir, &start_oid, &raw);
            if (err != GP_OK) goto cleanup;
            if (raw.type == GP_OBJ_TAG) {
                gp_tag_obj tag;
                err = gp_tag_parse(raw.data, raw.size, &tag);
                gp_raw_object_free(&raw);
                if (err != GP_OK) goto cleanup;
                start_oid = tag.target;
                gp_tag_free(&tag);
            } else {
                gp_raw_object_free(&raw);
                break;
            }
        }
    }

    /* Seed frontier with start_oid */
    f_cap = 16;
    frontier = (gp_log_node *)malloc(f_cap * sizeof(gp_log_node));
    if (!frontier) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory allocating log frontier");
        goto cleanup;
    }

    err = gp_log_load_commit(repo, &start_oid, &frontier[0].commit);
    if (err != GP_OK) goto cleanup;
    frontier[0].oid = start_oid;
    f_count = 1;
    err = gp_oid_set_add(&seen, &start_oid);
    if (err != GP_OK) goto cleanup;

    while (f_count > 0 && (max_count == 0 || out->count < max_count)) {
        /* Pick node with highest committer timestamp */
        size_t best = 0;
        gp_log_node cur;
        for (i = 1; i < f_count; i++) {
            if (frontier[i].commit.committer.time > frontier[best].commit.committer.time) {
                best = i;
            }
        }
        cur = frontier[best];
        frontier[best] = frontier[--f_count];

        /* Append to output list */
        if (out->count == out->cap) {
            size_t new_cap = out->cap ? out->cap * 2 : 32;
            gp_log_entry *tmp = (gp_log_entry *)realloc(out->entries, new_cap * sizeof(gp_log_entry));
            if (!tmp) {
                gp_commit_free(&cur.commit);
                err = gp_set_error(GP_ERR_NOMEM, "out of memory growing log list");
                goto cleanup;
            }
            out->entries = tmp;
            out->cap = new_cap;
        }
        out->entries[out->count].oid = cur.oid;
        out->entries[out->count].commit = cur.commit;
        out->count++;

        /* Enqueue unseen parents */
        for (i = 0; i < cur.commit.parent_count; i++) {
            const gp_oid *poid = &cur.commit.parents[i];
            if (gp_oid_set_contains(&seen, poid)) continue;

            if (f_count == f_cap) {
                size_t new_cap = f_cap * 2;
                gp_log_node *tmp = (gp_log_node *)realloc(frontier, new_cap * sizeof(gp_log_node));
                if (!tmp) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory growing log frontier");
                    goto cleanup;
                }
                frontier = tmp;
                f_cap = new_cap;
            }

            err = gp_log_load_commit(repo, poid, &frontier[f_count].commit);
            if (err != GP_OK) goto cleanup;
            frontier[f_count].oid = *poid;
            f_count++;

            err = gp_oid_set_add(&seen, poid);
            if (err != GP_OK) goto cleanup;
        }
    }

cleanup:
    for (i = 0; i < f_count; i++) {
        gp_commit_free(&frontier[i].commit);
    }
    free(frontier);
    free(seen.items);
    if (err != GP_OK) {
        gp_log_list_free(out);
    }
    return err;
}
