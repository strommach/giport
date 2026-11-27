#include "gitport/ops.h"
#include "gitport/config.h"
#include "gitport/index.h"
#include "gitport/ref.h"
#include "gitport/status.h"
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

/* ============================================================================
 * Branches & Tags
 * ============================================================================ */

static gp_error_t gp_list_short_refs(
    const gp_repo *repo,
    const char    *prefix,
    char        ***out_names,
    size_t        *out_count
) {
    char **full_names = NULL;
    size_t count = 0;
    size_t plen = strlen(prefix);
    size_t i;
    gp_error_t err;

    err = gp_ref_list(repo, prefix, &full_names, &count);
    if (err != GP_OK) return err;

    for (i = 0; i < count; i++) {
        size_t slen = strlen(full_names[i]) - plen;
        memmove(full_names[i], full_names[i] + plen, slen + 1);
    }

    *out_names = full_names;
    *out_count = count;
    return GP_OK;
}

GP_API gp_error_t gp_branch_list(const gp_repo *repo, char ***out_names, size_t *out_count) {
    return gp_list_short_refs(repo, "refs/heads/", out_names, out_count);
}

GP_API gp_error_t gp_branch_current(const gp_repo *repo, char **out_name) {
    gp_ref head;
    const char *prefix = "refs/heads/";
    size_t plen = strlen(prefix);
    gp_error_t err;

    if (!repo || !out_name) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_current arguments");
    }
    *out_name = NULL;

    err = gp_ref_lookup(repo, "HEAD", &head);
    if (err != GP_OK) return err;

    if (head.type != GP_REF_SYMBOLIC || strncmp(head.symref_target, prefix, plen) != 0) {
        gp_ref_free(&head);
        return gp_set_error(GP_ERR_NOT_FOUND, "HEAD is detached");
    }

    {
        size_t n = strlen(head.symref_target + plen);
        char *copy = (char *)malloc(n + 1);
        if (!copy) {
            gp_ref_free(&head);
            return gp_set_error(GP_ERR_NOMEM, "out of memory copying branch name");
        }
        memcpy(copy, head.symref_target + plen, n + 1);
        *out_name = copy;
    }
    gp_ref_free(&head);
    return GP_OK;
}

GP_API gp_error_t gp_branch_create(
    const gp_repo *repo,
    const char    *name,
    const char    *start_rev,
    bool           force
) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_oid target_oid;
    gp_ref existing;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_create arguments");
    }

    err = gp_ref_dwim(repo, start_rev ? start_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_buf_printf(&full_ref, "refs/heads/%s", name);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, full_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "branch already exists: %s", name);
        goto cleanup;
    }

    err = gp_ref_write_direct(repo, full_ref.data, &target_oid, "branch: Created", NULL);

cleanup:
    gp_buf_free(&full_ref);
    return err;
}

GP_API gp_error_t gp_branch_delete(const gp_repo *repo, const char *name) {
    char *cur = NULL;
    gp_buf full_ref = GP_BUF_INIT;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_delete arguments");
    }

    if (gp_branch_current(repo, &cur) == GP_OK) {
        bool is_current = (strcmp(cur, name) == 0);
        free(cur);
        if (is_current) {
            return gp_set_error(GP_ERR_INVALID_ARG, "cannot delete currently checked-out branch '%s'", name);
        }
    }

    err = gp_buf_printf(&full_ref, "refs/heads/%s", name);
    if (err == GP_OK) {
        err = gp_ref_delete(repo, full_ref.data);
    }
    gp_buf_free(&full_ref);
    return err;
}

GP_API gp_error_t gp_branch_rename(
    const gp_repo *repo,
    const char    *old_name,
    const char    *new_name,
    bool           force
) {
    gp_buf old_ref = GP_BUF_INIT;
    gp_buf new_ref = GP_BUF_INIT;
    gp_oid target_oid;
    gp_ref existing;
    char *cur = NULL;
    bool was_current = false;
    gp_error_t err;

    if (!repo || !old_name || !new_name || old_name[0] == '\0' || new_name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_branch_rename arguments");
    }

    err = gp_buf_printf(&old_ref, "refs/heads/%s", old_name);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_printf(&new_ref, "refs/heads/%s", new_name);
    if (err != GP_OK) goto cleanup;

    err = gp_ref_resolve(repo, old_ref.data, &target_oid);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, new_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "branch already exists: %s", new_name);
        goto cleanup;
    }

    if (gp_branch_current(repo, &cur) == GP_OK) {
        was_current = (strcmp(cur, old_name) == 0);
        free(cur);
    }

    err = gp_ref_write_direct(repo, new_ref.data, &target_oid, "branch: renamed", NULL);
    if (err != GP_OK) goto cleanup;

    if (was_current) {
        err = gp_ref_write_symbolic(repo, "HEAD", new_ref.data);
        if (err != GP_OK) goto cleanup;
    }

    if (strcmp(old_name, new_name) != 0) {
        err = gp_ref_delete(repo, old_ref.data);
    }

cleanup:
    gp_buf_free(&old_ref);
    gp_buf_free(&new_ref);
    return err;
}

GP_API gp_error_t gp_tag_list(const gp_repo *repo, char ***out_names, size_t *out_count) {
    return gp_list_short_refs(repo, "refs/tags/", out_names, out_count);
}

GP_API gp_error_t gp_tag_create_lightweight(
    const gp_repo *repo,
    const char    *name,
    const char    *target_rev,
    bool           force
) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_oid target_oid;
    gp_ref existing;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_tag_create_lightweight arguments");
    }

    err = gp_ref_dwim(repo, target_rev ? target_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_buf_printf(&full_ref, "refs/tags/%s", name);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, full_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "tag already exists: %s", name);
        goto cleanup;
    }

    err = gp_ref_write_direct(repo, full_ref.data, &target_oid, NULL, NULL);

cleanup:
    gp_buf_free(&full_ref);
    return err;
}

GP_API gp_error_t gp_tag_create_annotated(
    const gp_repo      *repo,
    const char         *name,
    const char         *target_rev,
    const char         *message,
    const gp_signature *tagger,
    bool                force,
    gp_oid             *out_tag_oid
) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_oid target_oid, tag_oid;
    gp_raw_object target_raw;
    gp_tag_obj tag_obj;
    gp_config cfg;
    bool cfg_loaded = false;
    gp_ref existing;
    uint8_t *raw = NULL;
    size_t raw_len = 0;
    gp_error_t err;

    if (!repo || !name || name[0] == '\0' || !message) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_tag_create_annotated arguments");
    }

    gp_config_init(&cfg);
    memset(&tag_obj, 0, sizeof(tag_obj));
    memset(&target_raw, 0, sizeof(target_raw));

    err = gp_ref_dwim(repo, target_rev ? target_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_buf_printf(&full_ref, "refs/tags/%s", name);
    if (err != GP_OK) goto cleanup;

    if (!force && gp_ref_lookup(repo, full_ref.data, &existing) == GP_OK) {
        gp_ref_free(&existing);
        err = gp_set_error(GP_ERR_EXISTS, "tag already exists: %s", name);
        goto cleanup;
    }

    err = gp_odb_read(repo->objects_dir, &target_oid, &target_raw);
    if (err != GP_OK) goto cleanup;

    tag_obj.target = target_oid;
    tag_obj.target_type = target_raw.type;
    tag_obj.name = (char *)name;
    tag_obj.has_tagger = true;
    err = gp_resolve_sig(repo, tagger, &cfg, &cfg_loaded, &tag_obj.tagger);
    gp_raw_object_free(&target_raw);
    if (err != GP_OK) goto cleanup;

    {
        gp_buf msg_buf = GP_BUF_INIT;
        size_t mlen = strlen(message);
        err = gp_buf_put(&msg_buf, message, mlen);
        if (err == GP_OK && (mlen == 0 || message[mlen - 1] != '\n')) {
            err = gp_buf_putc(&msg_buf, '\n');
        }
        if (err != GP_OK) {
            gp_buf_free(&msg_buf);
            goto cleanup;
        }
        tag_obj.message = msg_buf.data;
        err = gp_tag_serialize(&tag_obj, &raw, &raw_len);
        gp_buf_free(&msg_buf);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_odb_write(repo->objects_dir, GP_OBJ_TAG, raw, raw_len, &tag_oid);
    if (err != GP_OK) goto cleanup;

    err = gp_ref_write_direct(repo, full_ref.data, &tag_oid, NULL, NULL);
    if (err == GP_OK && out_tag_oid) {
        *out_tag_oid = tag_oid;
    }

cleanup:
    free(raw);
    gp_buf_free(&full_ref);
    if (cfg_loaded) gp_config_free(&cfg);
    return err;
}

GP_API gp_error_t gp_tag_delete(const gp_repo *repo, const char *name) {
    gp_buf full_ref = GP_BUF_INIT;
    gp_error_t err;
    if (!repo || !name || name[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_tag_delete arguments");
    }
    err = gp_buf_printf(&full_ref, "refs/tags/%s", name);
    if (err == GP_OK) {
        err = gp_ref_delete(repo, full_ref.data);
    }
    gp_buf_free(&full_ref);
    return err;
}

/* ============================================================================
 * Checkout & Reset
 * ============================================================================ */

static gp_error_t gp_workdir_apply_tree(const gp_repo *repo, const gp_oid *tree_oid) {
    gp_index old_idx, new_idx;
    size_t i;
    gp_error_t err;

    gp_index_init(&old_idx);
    gp_index_init(&new_idx);

    err = gp_index_read(repo, &old_idx);
    if (err != GP_OK) goto cleanup;

    err = gp_index_read_tree(repo, tree_oid, &new_idx);
    if (err != GP_OK) goto cleanup;

    /* Remove tracked files present in old_idx but not in new_idx */
    for (i = 0; i < old_idx.count; i++) {
        if (!gp_index_find(&new_idx, old_idx.entries[i].path, 0)) {
            gp_buf abs_path = GP_BUF_INIT;
            if (gp_path_join(&abs_path, repo->workdir, old_idx.entries[i].path) == GP_OK &&
                gp_fs_is_file(abs_path.data)) {
                (void)gp_fs_remove(abs_path.data);
            }
            gp_buf_free(&abs_path);
        }
    }

    /* Materialize files from new_idx to working tree and populate stat cache */
    for (i = 0; i < new_idx.count; i++) {
        gp_index_entry *ie = &new_idx.entries[i];
        gp_buf abs_path = GP_BUF_INIT;
        gp_raw_object blob;
        gp_stat_info st;

        err = gp_path_join(&abs_path, repo->workdir, ie->path);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        err = gp_odb_read(repo->objects_dir, &ie->oid, &blob);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        err = gp_fs_write_file(abs_path.data, blob.data, blob.size,
                               (ie->mode == GP_MODE_EXEC) ? 0755u : 0644u);
        gp_raw_object_free(&blob);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        if (gp_fs_stat(abs_path.data, &st) == GP_OK) {
            ie->ctime_sec  = (uint32_t)st.ctime_sec;
            ie->ctime_nsec = st.ctime_nsec;
            ie->mtime_sec  = (uint32_t)st.mtime_sec;
            ie->mtime_nsec = st.mtime_nsec;
            ie->dev        = st.dev;
            ie->ino        = st.ino;
            ie->uid        = st.uid;
            ie->gid        = st.gid;
            ie->file_size  = (uint32_t)st.size;
        }
        gp_buf_free(&abs_path);
    }

    err = gp_index_write(repo, &new_idx);

cleanup:
    gp_index_free(&old_idx);
    gp_index_free(&new_idx);
    return err;
}

static bool gp_repo_has_tracked_changes(const gp_repo *repo) {
    gp_status_list st;
    size_t i;
    bool dirty = false;
    if (gp_status(repo, false, &st) != GP_OK) return false;
    for (i = 0; i < st.count; i++) {
        uint32_t f = st.entries[i].flags;
        if (f & (GP_STATUS_INDEX_NEW | GP_STATUS_INDEX_MODIFIED | GP_STATUS_INDEX_DELETED |
                 GP_STATUS_WT_MODIFIED | GP_STATUS_WT_DELETED | GP_STATUS_CONFLICTED)) {
            dirty = true;
            break;
        }
    }
    gp_status_list_free(&st);
    return dirty;
}

GP_API gp_error_t gp_checkout(const gp_repo *repo, const char *target, bool force) {
    gp_buf branch_ref = GP_BUF_INIT;
    gp_ref ref_check;
    bool is_branch = false;
    gp_oid target_oid;
    gp_commit_obj commit;
    gp_error_t err;

    if (!repo || !target || target[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_checkout arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot checkout in a bare repository");
    }

    if (!force && gp_repo_has_tracked_changes(repo)) {
        return gp_set_error(GP_ERR_DIRTY, "working tree or index has uncommitted changes");
    }

    err = gp_buf_printf(&branch_ref, "refs/heads/%s", target);
    if (err != GP_OK) goto cleanup;

    if (gp_ref_lookup(repo, branch_ref.data, &ref_check) == GP_OK) {
        is_branch = true;
        gp_ref_free(&ref_check);
        err = gp_ref_resolve(repo, branch_ref.data, &target_oid);
    } else {
        err = gp_ref_dwim(repo, target, &target_oid);
    }
    if (err != GP_OK) goto cleanup;

    /* Peel annotated tag if needed */
    {
        gp_raw_object raw;
        err = gp_odb_read(repo->objects_dir, &target_oid, &raw);
        if (err != GP_OK) goto cleanup;
        if (raw.type == GP_OBJ_TAG) {
            gp_tag_obj tag;
            err = gp_tag_parse(raw.data, raw.size, &tag);
            gp_raw_object_free(&raw);
            if (err != GP_OK) goto cleanup;
            target_oid = tag.target;
            gp_tag_free(&tag);
        } else {
            gp_raw_object_free(&raw);
        }
    }

    err = gp_log_load_commit(repo, &target_oid, &commit);
    if (err != GP_OK) goto cleanup;

    err = gp_workdir_apply_tree(repo, &commit.tree);
    gp_commit_free(&commit);
    if (err != GP_OK) goto cleanup;

    if (is_branch) {
        err = gp_ref_write_symbolic(repo, "HEAD", branch_ref.data);
    } else {
        err = gp_ref_write_direct(repo, "HEAD", &target_oid, "checkout: detached HEAD", NULL);
    }

cleanup:
    gp_buf_free(&branch_ref);
    return err;
}

GP_API gp_error_t gp_reset(const gp_repo *repo, const char *target_rev, gp_reset_mode_t mode) {
    gp_oid target_oid;
    gp_commit_obj commit;
    gp_ref head_ref;
    gp_error_t err;

    if (!repo) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_reset arguments");
    }
    if (mode == GP_RESET_HARD && (repo->is_bare || !repo->workdir)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot hard-reset a bare repository");
    }

    memset(&head_ref, 0, sizeof(head_ref));
    err = gp_ref_dwim(repo, target_rev ? target_rev : "HEAD", &target_oid);
    if (err != GP_OK) return err;

    err = gp_log_load_commit(repo, &target_oid, &commit);
    if (err != GP_OK) return err;

    /* Move HEAD (or current branch ref) */
    err = gp_ref_lookup(repo, "HEAD", &head_ref);
    if (err != GP_OK) {
        gp_commit_free(&commit);
        return err;
    }

    if (head_ref.type == GP_REF_SYMBOLIC) {
        err = gp_ref_write_direct(repo, head_ref.symref_target, &target_oid, "reset: moving", NULL);
    } else {
        err = gp_ref_write_direct(repo, "HEAD", &target_oid, "reset: moving", NULL);
    }
    gp_ref_free(&head_ref);
    if (err != GP_OK) {
        gp_commit_free(&commit);
        return err;
    }

    if (mode == GP_RESET_MIXED) {
        gp_index idx;
        gp_index_init(&idx);
        err = gp_index_read_tree(repo, &commit.tree, &idx);
        if (err == GP_OK) {
            err = gp_index_write(repo, &idx);
        }
        gp_index_free(&idx);
    } else if (mode == GP_RESET_HARD) {
        err = gp_workdir_apply_tree(repo, &commit.tree);
    }

    gp_commit_free(&commit);
    return err;
}
