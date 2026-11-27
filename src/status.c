#include "gitport/status.h"
#include "gitport/index.h"
#include "gitport/object.h"
#include "gitport/ref.h"
#include "internal/buf.h"
#include "internal/ignore.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"

#include <stdlib.h>
#include <string.h>

static char *gp_status_strdup(const char *s) {
    size_t n = strlen(s);
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

GP_API void gp_status_list_free(gp_status_list *list) {
    size_t i;
    if (!list) return;
    for (i = 0; i < list->count; i++) {
        free(list->entries[i].path);
    }
    free(list->entries);
    list->entries = NULL;
    list->count = 0;
    list->cap = 0;
}

GP_API uint32_t gp_status_find(const gp_status_list *list, const char *path) {
    size_t i;
    if (!list || !path) return GP_STATUS_CURRENT;
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].path, path) == 0) {
            return list->entries[i].flags;
        }
    }
    return GP_STATUS_CURRENT;
}

static gp_error_t gp_status_or_flag(gp_status_list *list, const char *path, uint32_t flag) {
    size_t i;
    for (i = 0; i < list->count; i++) {
        if (strcmp(list->entries[i].path, path) == 0) {
            list->entries[i].flags |= flag;
            return GP_OK;
        }
    }
    if (list->count == list->cap) {
        size_t new_cap = list->cap ? list->cap * 2 : 32;
        gp_status_entry *tmp = (gp_status_entry *)realloc(list->entries, new_cap * sizeof(gp_status_entry));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing status list");
        list->entries = tmp;
        list->cap = new_cap;
    }
    list->entries[list->count].path = gp_status_strdup(path);
    if (!list->entries[list->count].path) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying status path");
    }
    list->entries[list->count].flags = flag;
    list->count++;
    return GP_OK;
}

static bool gp_index_has_any_stage(const gp_index *idx, const char *path) {
    size_t i;
    for (i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].path, path) == 0) return true;
    }
    return false;
}

typedef struct gp_wt_walk_ctx {
    const gp_repo        *repo;
    const gp_index       *idx;
    const gp_ignore_list *ignores;
    gp_status_list       *out;
    bool                  include_ignored;
    const char           *rel_prefix;
} gp_wt_walk_ctx;

static gp_error_t gp_wt_walk_dir(gp_wt_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix);

static gp_error_t gp_wt_walk_cb(const char *name, bool is_dir, void *payload) {
    gp_wt_walk_ctx *ctx = (gp_wt_walk_ctx *)payload;
    gp_buf rel = GP_BUF_INIT;
    gp_buf abs_path = GP_BUF_INIT;
    bool ignored;
    gp_error_t err = GP_OK;

    if (strcmp(name, ".git") == 0) return GP_OK;

    if (ctx->rel_prefix && ctx->rel_prefix[0] != '\0') {
        err = gp_buf_printf(&rel, "%s/%s", ctx->rel_prefix, name);
    } else {
        err = gp_buf_puts(&rel, name);
    }
    if (err != GP_OK) goto cleanup;

    ignored = gp_ignore_match(ctx->ignores, rel.data, is_dir);

    if (is_dir) {
        if (ignored && !ctx->include_ignored) {
            goto cleanup;
        }
        err = gp_path_join(&abs_path, ctx->repo->workdir, rel.data);
        if (err == GP_OK) {
            err = gp_wt_walk_dir(ctx, abs_path.data, rel.data);
        }
    } else {
        if (!gp_index_has_any_stage(ctx->idx, rel.data)) {
            if (ignored) {
                if (ctx->include_ignored) {
                    err = gp_status_or_flag(ctx->out, rel.data, GP_STATUS_IGNORED);
                }
            } else {
                err = gp_status_or_flag(ctx->out, rel.data, GP_STATUS_WT_NEW);
            }
        }
    }

cleanup:
    gp_buf_free(&rel);
    gp_buf_free(&abs_path);
    return err;
}

static gp_error_t gp_wt_walk_dir(gp_wt_walk_ctx *ctx, const char *abs_dir, const char *rel_prefix) {
    gp_wt_walk_ctx sub = *ctx;
    sub.rel_prefix = rel_prefix;
    return gp_fs_listdir(abs_dir, gp_wt_walk_cb, &sub);
}

static int gp_status_entry_cmp(const void *va, const void *vb) {
    const gp_status_entry *a = (const gp_status_entry *)va;
    const gp_status_entry *b = (const gp_status_entry *)vb;
    return strcmp(a->path, b->path);
}

GP_API gp_error_t gp_status(const gp_repo *repo, bool include_ignored, gp_status_list *out_list) {
    gp_index head_idx, idx;
    gp_ignore_list ignores;
    gp_oid head_oid;
    size_t i;
    gp_error_t err = GP_OK;

    if (!repo || !out_list) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid status arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot compute status on a bare repository");
    }

    memset(out_list, 0, sizeof(*out_list));
    gp_index_init(&head_idx);
    gp_index_init(&idx);
    gp_ignore_init(&ignores);

    /* 1. Load HEAD tree if HEAD points to an existing commit */
    if (gp_ref_resolve(repo, "HEAD", &head_oid) == GP_OK) {
        gp_raw_object raw;
        gp_commit_obj commit;
        err = gp_odb_read(repo->objects_dir, &head_oid, &raw);
        if (err != GP_OK) goto cleanup;
        err = gp_commit_parse(raw.data, raw.size, &commit);
        gp_raw_object_free(&raw);
        if (err != GP_OK) goto cleanup;
        err = gp_index_read_tree(repo, &commit.tree, &head_idx);
        gp_commit_free(&commit);
        if (err != GP_OK) goto cleanup;
    }

    /* 2. Read staging index */
    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    /* 3. Load ignore rules */
    err = gp_ignore_load_repo(repo, &ignores);
    if (err != GP_OK) goto cleanup;

    /* 4. Compare HEAD vs Index & Index vs Workdir */
    for (i = 0; i < idx.count; i++) {
        const gp_index_entry *ie = &idx.entries[i];
        if (GP_INDEX_STAGE(ie) != 0) {
            err = gp_status_or_flag(out_list, ie->path, GP_STATUS_CONFLICTED);
            if (err != GP_OK) goto cleanup;
            continue;
        }

        /* HEAD vs Index */
        {
            const gp_index_entry *he = gp_index_find(&head_idx, ie->path, 0);
            if (!he) {
                err = gp_status_or_flag(out_list, ie->path, GP_STATUS_INDEX_NEW);
                if (err != GP_OK) goto cleanup;
            } else if (!gp_oid_equal(&he->oid, &ie->oid) || he->mode != ie->mode) {
                err = gp_status_or_flag(out_list, ie->path, GP_STATUS_INDEX_MODIFIED);
                if (err != GP_OK) goto cleanup;
            }
        }

        /* Index vs Workdir */
        {
            gp_buf abs_path = GP_BUF_INIT;
            gp_buf content = GP_BUF_INIT;
            gp_stat_info st;

            err = gp_path_join(&abs_path, repo->workdir, ie->path);
            if (err == GP_OK) {
                if (gp_fs_stat(abs_path.data, &st) != GP_OK || (!st.is_file && !st.is_symlink)) {
                    err = gp_status_or_flag(out_list, ie->path, GP_STATUS_WT_DELETED);
                } else {
                    gp_oid wt_oid;
                    err = gp_fs_read_file(abs_path.data, &content);
                    if (err == GP_OK) {
                        err = gp_odb_hash(GP_OBJ_BLOB, content.data, content.len, &wt_oid);
                    }
                    if (err == GP_OK && !gp_oid_equal(&wt_oid, &ie->oid)) {
                        err = gp_status_or_flag(out_list, ie->path, GP_STATUS_WT_MODIFIED);
                    }
                }
            }
            gp_buf_free(&abs_path);
            gp_buf_free(&content);
            if (err != GP_OK) goto cleanup;
        }
    }

    /* Paths in HEAD but removed from Index */
    for (i = 0; i < head_idx.count; i++) {
        const gp_index_entry *he = &head_idx.entries[i];
        if (!gp_index_has_any_stage(&idx, he->path)) {
            err = gp_status_or_flag(out_list, he->path, GP_STATUS_INDEX_DELETED);
            if (err != GP_OK) goto cleanup;
        }
    }

    /* 5. Walk working tree for untracked / ignored files */
    {
        gp_wt_walk_ctx wctx;
        wctx.repo = repo;
        wctx.idx = &idx;
        wctx.ignores = &ignores;
        wctx.out = out_list;
        wctx.include_ignored = include_ignored;
        wctx.rel_prefix = "";
        err = gp_wt_walk_dir(&wctx, repo->workdir, "");
        if (err != GP_OK) goto cleanup;
    }

    if (out_list->count > 1) {
        qsort(out_list->entries, out_list->count, sizeof(gp_status_entry), gp_status_entry_cmp);
    }

cleanup:
    gp_index_free(&head_idx);
    gp_index_free(&idx);
    gp_ignore_free(&ignores);
    if (err != GP_OK) {
        gp_status_list_free(out_list);
    }
    return err;
}
