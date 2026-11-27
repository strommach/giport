#include "gitport/ops.h"
#include "gitport/config.h"
#include "gitport/diff.h"
#include "gitport/index.h"
#include "gitport/ref.h"
#include "gitport/status.h"
#include "internal/buf.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"

#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Merge-Base (Lowest Common Ancestor via BFS)
 * ============================================================================ */

typedef struct gp_bfs_list {
    gp_oid *items;
    size_t  count;
    size_t  cap;
} gp_bfs_list;

static bool gp_bfs_contains(const gp_bfs_list *list, const gp_oid *oid) {
    size_t i;
    for (i = 0; i < list->count; i++) {
        if (gp_oid_equal(&list->items[i], oid)) return true;
    }
    return false;
}

static gp_error_t gp_bfs_push(gp_bfs_list *list, const gp_oid *oid) {
    if (gp_bfs_contains(list, oid)) return GP_OK;
    if (list->count == list->cap) {
        size_t nc = list->cap ? list->cap * 2 : 32;
        gp_oid *tmp = (gp_oid *)realloc(list->items, nc * sizeof(gp_oid));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory in merge-base BFS");
        list->items = tmp;
        list->cap = nc;
    }
    list->items[list->count++] = *oid;
    return GP_OK;
}

static gp_error_t gp_merge_load_commit(const gp_repo *repo, const gp_oid *oid, gp_commit_obj *out) {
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

GP_API gp_error_t gp_merge_base(
    const gp_repo *repo,
    const char    *rev_a,
    const char    *rev_b,
    gp_oid        *out_base_oid
) {
    gp_oid oid_a, oid_b;
    gp_bfs_list anc_a = { NULL, 0, 0 };
    gp_bfs_list queue_b = { NULL, 0, 0 };
    size_t idx = 0;
    gp_error_t err = GP_OK;

    if (!repo || !rev_a || !rev_b || !out_base_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_merge_base arguments");
    }

    err = gp_ref_dwim(repo, rev_a, &oid_a);
    if (err != GP_OK) return err;
    err = gp_ref_dwim(repo, rev_b, &oid_b);
    if (err != GP_OK) return err;

    /* Collect all ancestors of A via BFS */
    err = gp_bfs_push(&anc_a, &oid_a);
    if (err != GP_OK) goto cleanup;

    while (idx < anc_a.count) {
        gp_commit_obj cm;
        size_t i;
        err = gp_merge_load_commit(repo, &anc_a.items[idx++], &cm);
        if (err != GP_OK) goto cleanup;
        for (i = 0; i < cm.parent_count; i++) {
            err = gp_bfs_push(&anc_a, &cm.parents[i]);
            if (err != GP_OK) {
                gp_commit_free(&cm);
                goto cleanup;
            }
        }
        gp_commit_free(&cm);
    }

    /* BFS from B; first commit in anc_a is the lowest common ancestor */
    idx = 0;
    err = gp_bfs_push(&queue_b, &oid_b);
    if (err != GP_OK) goto cleanup;

    while (idx < queue_b.count) {
        gp_oid cur = queue_b.items[idx++];
        gp_commit_obj cm;
        size_t i;

        if (gp_bfs_contains(&anc_a, &cur)) {
            *out_base_oid = cur;
            err = GP_OK;
            goto cleanup;
        }

        err = gp_merge_load_commit(repo, &cur, &cm);
        if (err != GP_OK) goto cleanup;
        for (i = 0; i < cm.parent_count; i++) {
            err = gp_bfs_push(&queue_b, &cm.parents[i]);
            if (err != GP_OK) {
                gp_commit_free(&cm);
                goto cleanup;
            }
        }
        gp_commit_free(&cm);
    }

    err = gp_set_error(GP_ERR_NOT_FOUND, "no common ancestor between '%s' and '%s'", rev_a, rev_b);

cleanup:
    free(anc_a.items);
    free(queue_b.items);
    return err;
}

/* ============================================================================
 * 3-Way Line-Level Merge
 * ============================================================================ */

typedef struct gp_m3_slice {
    const char *ptr;
    size_t      len;
} gp_m3_slice;

typedef struct gp_m3_hunk {
    size_t       base_start; /* 0-based inclusive */
    size_t       base_end;   /* 0-based exclusive */
    gp_m3_slice *lines;      /* replacement lines */
    size_t       line_count;
} gp_m3_hunk;

typedef struct gp_m3_hunk_list {
    gp_m3_hunk *items;
    size_t      count;
    size_t      cap;
} gp_m3_hunk_list;

static void gp_m3_hunks_free(gp_m3_hunk_list *hl) {
    size_t i;
    for (i = 0; i < hl->count; i++) {
        free(hl->items[i].lines);
    }
    free(hl->items);
    hl->items = NULL;
    hl->count = 0;
    hl->cap = 0;
}

static gp_error_t gp_m3_split_lines(const char *text, size_t len, gp_m3_slice **out, size_t *out_count) {
    gp_m3_slice *arr = NULL;
    size_t count = 0, cap = 0, pos = 0;
    *out = NULL;
    *out_count = 0;
    while (pos < len) {
        const char *nl = (const char *)memchr(text + pos, '\n', len - pos);
        size_t llen = nl ? (size_t)(nl - (text + pos)) : (len - pos);
        if (count == cap) {
            size_t nc = cap ? cap * 2 : 32;
            gp_m3_slice *tmp = (gp_m3_slice *)realloc(arr, nc * sizeof(gp_m3_slice));
            if (!tmp) { free(arr); return gp_set_error(GP_ERR_NOMEM, "oom"); }
            arr = tmp; cap = nc;
        }
        arr[count].ptr = text + pos;
        arr[count].len = llen;
        count++;
        pos = nl ? (size_t)((nl - text) + 1) : len;
    }
    *out = arr;
    *out_count = count;
    return GP_OK;
}

/* Extract edit hunks anchored to 0-based base line intervals from gp_diff_lines */
static gp_error_t gp_m3_extract_hunks(const gp_diff_line *dl, size_t dl_count, gp_m3_hunk_list *out) {
    size_t i = 0;
    size_t base_pos = 0;

    memset(out, 0, sizeof(*out));
    while (i < dl_count) {
        if (dl[i].origin == GP_DIFF_LINE_CONTEXT) {
            base_pos++;
            i++;
            continue;
        }
        {
            size_t b_start = base_pos;
            gp_m3_slice *repl = NULL;
            size_t r_count = 0, r_cap = 0;

            while (i < dl_count && dl[i].origin != GP_DIFF_LINE_CONTEXT) {
                if (dl[i].origin == GP_DIFF_LINE_DELETION) {
                    base_pos++;
                } else if (dl[i].origin == GP_DIFF_LINE_ADDITION) {
                    if (r_count == r_cap) {
                        size_t nc = r_cap ? r_cap * 2 : 8;
                        gp_m3_slice *tmp = (gp_m3_slice *)realloc(repl, nc * sizeof(gp_m3_slice));
                        if (!tmp) { free(repl); return gp_set_error(GP_ERR_NOMEM, "oom"); }
                        repl = tmp; r_cap = nc;
                    }
                    repl[r_count].ptr = dl[i].text;
                    repl[r_count].len = dl[i].len;
                    r_count++;
                }
                i++;
            }

            if (out->count == out->cap) {
                size_t nc = out->cap ? out->cap * 2 : 16;
                gp_m3_hunk *tmp = (gp_m3_hunk *)realloc(out->items, nc * sizeof(gp_m3_hunk));
                if (!tmp) { free(repl); return gp_set_error(GP_ERR_NOMEM, "oom"); }
                out->items = tmp; out->cap = nc;
            }
            out->items[out->count].base_start = b_start;
            out->items[out->count].base_end = base_pos;
            out->items[out->count].lines = repl;
            out->items[out->count].line_count = r_count;
            out->count++;
        }
    }
    return GP_OK;
}

static gp_error_t gp_m3_emit_line(gp_buf *buf, const char *ptr, size_t len) {
    gp_error_t err = gp_buf_put(buf, ptr, len);
    if (err == GP_OK) err = gp_buf_putc(buf, '\n');
    return err;
}

static gp_error_t gp_m3_render_side(
    const gp_m3_slice    *base_lines,
    const gp_m3_hunk_list *hl,
    size_t                h_start,
    size_t                h_end,
    size_t                base_lo,
    size_t                base_hi,
    gp_buf               *out
) {
    size_t b = base_lo;
    size_t h;
    gp_error_t err;

    gp_buf_clear(out);
    for (h = h_start; h < h_end; h++) {
        const gp_m3_hunk *hk = &hl->items[h];
        size_t k;
        while (b < hk->base_start) {
            err = gp_m3_emit_line(out, base_lines[b].ptr, base_lines[b].len);
            if (err != GP_OK) return err;
            b++;
        }
        for (k = 0; k < hk->line_count; k++) {
            err = gp_m3_emit_line(out, hk->lines[k].ptr, hk->lines[k].len);
            if (err != GP_OK) return err;
        }
        b = hk->base_end;
    }
    while (b < base_hi) {
        err = gp_m3_emit_line(out, base_lines[b].ptr, base_lines[b].len);
        if (err != GP_OK) return err;
        b++;
    }
    return GP_OK;
}

static bool gp_m3_hunks_overlap(const gp_m3_hunk *a, const gp_m3_hunk *b) {
    /* Pure insertions at the exact same point conflict */
    if (a->base_start == a->base_end && b->base_start == b->base_end) {
        return a->base_start == b->base_start;
    }
    return a->base_start < b->base_end && b->base_start < a->base_end;
}

static gp_error_t gp_merge_text_3way(
    const char *base_data,   size_t base_len,
    const char *ours_data,   size_t ours_len,
    const char *theirs_data, size_t theirs_len,
    const char *their_label,
    gp_buf     *out_merged,
    bool       *out_conflict
) {
    gp_diff_line *dl_o = NULL, *dl_t = NULL;
    size_t dl_o_cnt = 0, dl_t_cnt = 0;
    gp_m3_slice *base_lines = NULL;
    size_t base_count = 0;
    gp_m3_hunk_list ho, ht;
    size_t b = 0, io = 0, it = 0;
    gp_error_t err = GP_OK;

    memset(&ho, 0, sizeof(ho));
    memset(&ht, 0, sizeof(ht));
    gp_buf_clear(out_merged);
    *out_conflict = false;

    err = gp_m3_split_lines(base_data, base_len, &base_lines, &base_count);
    if (err != GP_OK) goto cleanup;

    err = gp_diff_buffers(base_data, base_len, ours_data, ours_len, &dl_o, &dl_o_cnt);
    if (err != GP_OK) goto cleanup;
    err = gp_diff_buffers(base_data, base_len, theirs_data, theirs_len, &dl_t, &dl_t_cnt);
    if (err != GP_OK) goto cleanup;

    err = gp_m3_extract_hunks(dl_o, dl_o_cnt, &ho);
    if (err != GP_OK) goto cleanup;
    err = gp_m3_extract_hunks(dl_t, dl_t_cnt, &ht);
    if (err != GP_OK) goto cleanup;

    while (io < ho.count || it < ht.count) {
        bool has_o = (io < ho.count);
        bool has_t = (it < ht.count);

        if (has_o && has_t && gp_m3_hunks_overlap(&ho.items[io], &ht.items[it])) {
            /* Expand overlapping region across both hunk lists */
            size_t lo = ho.items[io].base_start < ht.items[it].base_start
                        ? ho.items[io].base_start : ht.items[it].base_start;
            size_t hi = ho.items[io].base_end > ht.items[it].base_end
                        ? ho.items[io].base_end : ht.items[it].base_end;
            size_t o_start = io, t_start = it;
            io++;
            it++;

            for (;;) {
                bool extended = false;
                while (io < ho.count && ho.items[io].base_start < hi) {
                    if (ho.items[io].base_end > hi) hi = ho.items[io].base_end;
                    io++;
                    extended = true;
                }
                while (it < ht.count && ht.items[it].base_start < hi) {
                    if (ht.items[it].base_end > hi) hi = ht.items[it].base_end;
                    it++;
                    extended = true;
                }
                if (!extended) break;
            }

            while (b < lo) {
                err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
                if (err != GP_OK) goto cleanup;
                b++;
            }

            {
                gp_buf o_buf = GP_BUF_INIT;
                gp_buf t_buf = GP_BUF_INIT;
                err = gp_m3_render_side(base_lines, &ho, o_start, io, lo, hi, &o_buf);
                if (err == GP_OK) err = gp_m3_render_side(base_lines, &ht, t_start, it, lo, hi, &t_buf);
                if (err == GP_OK) {
                    if (o_buf.len == t_buf.len &&
                        (o_buf.len == 0 || memcmp(o_buf.data, t_buf.data, o_buf.len) == 0)) {
                        /* Identical changes on both sides -> clean! */
                        err = gp_buf_put(out_merged, o_buf.data, o_buf.len);
                    } else {
                        *out_conflict = true;
                        err = gp_buf_puts(out_merged, "<<<<<<< HEAD\n");
                        if (err == GP_OK && o_buf.len > 0) err = gp_buf_put(out_merged, o_buf.data, o_buf.len);
                        if (err == GP_OK) err = gp_buf_puts(out_merged, "=======\n");
                        if (err == GP_OK && t_buf.len > 0) err = gp_buf_put(out_merged, t_buf.data, t_buf.len);
                        if (err == GP_OK) err = gp_buf_printf(out_merged, ">>>>>>> %s\n", their_label);
                    }
                }
                gp_buf_free(&o_buf);
                gp_buf_free(&t_buf);
                if (err != GP_OK) goto cleanup;
            }
            b = hi;
        } else if (has_o && (!has_t || ho.items[io].base_start < ht.items[it].base_start ||
                   (ho.items[io].base_start == ht.items[it].base_start && ho.items[io].base_end <= ht.items[it].base_start))) {
            const gp_m3_hunk *hk = &ho.items[io++];
            size_t k;
            while (b < hk->base_start) {
                err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
                if (err != GP_OK) goto cleanup;
                b++;
            }
            for (k = 0; k < hk->line_count; k++) {
                err = gp_m3_emit_line(out_merged, hk->lines[k].ptr, hk->lines[k].len);
                if (err != GP_OK) goto cleanup;
            }
            b = hk->base_end;
        } else {
            const gp_m3_hunk *hk = &ht.items[it++];
            size_t k;
            while (b < hk->base_start) {
                err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
                if (err != GP_OK) goto cleanup;
                b++;
            }
            for (k = 0; k < hk->line_count; k++) {
                err = gp_m3_emit_line(out_merged, hk->lines[k].ptr, hk->lines[k].len);
                if (err != GP_OK) goto cleanup;
            }
            b = hk->base_end;
        }
    }

    while (b < base_count) {
        err = gp_m3_emit_line(out_merged, base_lines[b].ptr, base_lines[b].len);
        if (err != GP_OK) goto cleanup;
        b++;
    }

cleanup:
    gp_m3_hunks_free(&ho);
    gp_m3_hunks_free(&ht);
    gp_diff_lines_free(dl_o, dl_o_cnt);
    gp_diff_lines_free(dl_t, dl_t_cnt);
    free(base_lines);
    return err;
}

/* ============================================================================
 * High-Level Merge (gp_merge)
 * ============================================================================ */

static bool gp_merge_is_dirty(const gp_repo *repo) {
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

static gp_error_t gp_merge_add_stage(gp_index *idx, const gp_index_entry *src, uint8_t stage) {
    gp_index_entry e = *src;
    e.flags = (uint16_t)(((uint16_t)(stage & 3u)) << 12);
    return gp_index_add_entry(idx, &e);
}

static gp_error_t gp_merge_write_workdir_entry(
    const gp_repo        *repo,
    gp_index             *idx,
    const char           *path,
    uint32_t              mode,
    const void           *data,
    size_t                len,
    const gp_oid         *known_oid
) {
    gp_buf abs_path = GP_BUF_INIT;
    gp_oid oid;
    gp_stat_info st;
    gp_index_entry ie;
    gp_error_t err;

    if (known_oid) {
        oid = *known_oid;
    } else {
        err = gp_odb_write(repo->objects_dir, GP_OBJ_BLOB, data, len, &oid);
        if (err != GP_OK) return err;
    }

    err = gp_path_join(&abs_path, repo->workdir, path);
    if (err != GP_OK) {
        gp_buf_free(&abs_path);
        return err;
    }

    err = gp_fs_write_file(abs_path.data, data, len, (mode == GP_MODE_EXEC) ? 0755u : 0644u);
    if (err != GP_OK) {
        gp_buf_free(&abs_path);
        return err;
    }

    memset(&ie, 0, sizeof(ie));
    if (gp_fs_stat(abs_path.data, &st) == GP_OK) {
        ie.ctime_sec  = (uint32_t)st.ctime_sec;
        ie.ctime_nsec = st.ctime_nsec;
        ie.mtime_sec  = (uint32_t)st.mtime_sec;
        ie.mtime_nsec = st.mtime_nsec;
        ie.dev        = st.dev;
        ie.ino        = st.ino;
        ie.uid        = st.uid;
        ie.gid        = st.gid;
        ie.file_size  = (uint32_t)st.size;
    }
    ie.mode = mode;
    ie.oid = oid;
    ie.flags = 0;
    ie.path = (char *)path;
    gp_buf_free(&abs_path);

    return gp_index_add_entry(idx, &ie);
}

static gp_error_t gp_merge_collect_paths(
    const gp_index *a,
    const gp_index *b,
    const gp_index *c,
    char         ***out_paths,
    size_t         *out_count
) {
    char **paths = NULL;
    size_t count = 0, cap = 0;
    const gp_index *lists[3];
    int li;

    lists[0] = a; lists[1] = b; lists[2] = c;
    for (li = 0; li < 3; li++) {
        size_t i;
        for (i = 0; i < lists[li]->count; i++) {
            const char *p = lists[li]->entries[i].path;
            size_t j;
            bool exists = false;
            for (j = 0; j < count; j++) {
                if (strcmp(paths[j], p) == 0) { exists = true; break; }
            }
            if (!exists) {
                if (count == cap) {
                    size_t nc = cap ? cap * 2 : 32;
                    char **tmp = (char **)realloc(paths, nc * sizeof(char *));
                    if (!tmp) { free(paths); return gp_set_error(GP_ERR_NOMEM, "oom"); }
                    paths = tmp; cap = nc;
                }
                paths[count++] = (char *)p;
            }
        }
    }
    *out_paths = paths;
    *out_count = count;
    return GP_OK;
}

GP_API gp_error_t gp_merge(
    const gp_repo      *repo,
    const char         *their_rev,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_merge_status_t  *out_status,
    gp_oid             *out_commit_oid
) {
    gp_oid head_oid, their_oid, base_oid;
    gp_commit_obj cm_head, cm_theirs, cm_base;
    gp_index idx_base, idx_ours, idx_theirs, idx_merged;
    char **all_paths = NULL;
    size_t path_count = 0, i;
    bool any_conflict = false;
    gp_error_t err = GP_OK;

    if (!repo || !their_rev || their_rev[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid gp_merge arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot merge in a bare repository");
    }
    if (gp_merge_is_dirty(repo)) {
        return gp_set_error(GP_ERR_DIRTY, "cannot merge with uncommitted changes");
    }

    memset(&cm_head, 0, sizeof(cm_head));
    memset(&cm_theirs, 0, sizeof(cm_theirs));
    memset(&cm_base, 0, sizeof(cm_base));
    gp_index_init(&idx_base);
    gp_index_init(&idx_ours);
    gp_index_init(&idx_theirs);
    gp_index_init(&idx_merged);

    err = gp_ref_resolve(repo, "HEAD", &head_oid);
    if (err != GP_OK) goto cleanup;
    err = gp_ref_dwim(repo, their_rev, &their_oid);
    if (err != GP_OK) goto cleanup;

    /* Already same commit? */
    if (gp_oid_equal(&head_oid, &their_oid)) {
        if (out_status) *out_status = GP_MERGE_UP_TO_DATE;
        if (out_commit_oid) *out_commit_oid = head_oid;
        err = GP_OK;
        goto cleanup;
    }

    err = gp_merge_base(repo, "HEAD", their_rev, &base_oid);
    if (err != GP_OK) goto cleanup;

    /* Already up to date (theirs is an ancestor of HEAD) */
    if (gp_oid_equal(&base_oid, &their_oid)) {
        if (out_status) *out_status = GP_MERGE_UP_TO_DATE;
        if (out_commit_oid) *out_commit_oid = head_oid;
        err = GP_OK;
        goto cleanup;
    }

    /* Fast-forward (HEAD is an ancestor of theirs) */
    if (gp_oid_equal(&base_oid, &head_oid)) {
        err = gp_reset(repo, their_rev, GP_RESET_HARD);
        if (err == GP_OK) {
            if (out_status) *out_status = GP_MERGE_FAST_FORWARD;
            if (out_commit_oid) *out_commit_oid = their_oid;
        }
        goto cleanup;
    }

    /* True 3-way merge */
    err = gp_merge_load_commit(repo, &head_oid, &cm_head);
    if (err != GP_OK) goto cleanup;
    err = gp_merge_load_commit(repo, &their_oid, &cm_theirs);
    if (err != GP_OK) goto cleanup;
    err = gp_merge_load_commit(repo, &base_oid, &cm_base);
    if (err != GP_OK) goto cleanup;

    err = gp_index_read_tree(repo, &cm_base.tree, &idx_base);
    if (err != GP_OK) goto cleanup;
    err = gp_index_read_tree(repo, &cm_head.tree, &idx_ours);
    if (err != GP_OK) goto cleanup;
    err = gp_index_read_tree(repo, &cm_theirs.tree, &idx_theirs);
    if (err != GP_OK) goto cleanup;

    err = gp_merge_collect_paths(&idx_base, &idx_ours, &idx_theirs, &all_paths, &path_count);
    if (err != GP_OK) goto cleanup;

    for (i = 0; i < path_count; i++) {
        const char *path = all_paths[i];
        const gp_index_entry *eb = gp_index_find(&idx_base, path, 0);
        const gp_index_entry *eo = gp_index_find(&idx_ours, path, 0);
        const gp_index_entry *et = gp_index_find(&idx_theirs, path, 0);

        bool same_ot = (eo && et && gp_oid_equal(&eo->oid, &et->oid) && eo->mode == et->mode) || (!eo && !et);
        bool same_bo = (eb && eo && gp_oid_equal(&eb->oid, &eo->oid) && eb->mode == eo->mode) || (!eb && !eo);
        bool same_bt = (eb && et && gp_oid_equal(&eb->oid, &et->oid) && eb->mode == et->mode) || (!eb && !et);

        if (same_ot || same_bt) {
            /* Keep ours */
            if (eo) {
                gp_raw_object raw;
                err = gp_odb_read(repo->objects_dir, &eo->oid, &raw);
                if (err != GP_OK) goto cleanup;
                err = gp_merge_write_workdir_entry(repo, &idx_merged, path, eo->mode,
                                                   raw.data, raw.size, &eo->oid);
                gp_raw_object_free(&raw);
                if (err != GP_OK) goto cleanup;
            }
        } else if (same_bo) {
            /* Take theirs */
            if (et) {
                gp_raw_object raw;
                err = gp_odb_read(repo->objects_dir, &et->oid, &raw);
                if (err != GP_OK) goto cleanup;
                err = gp_merge_write_workdir_entry(repo, &idx_merged, path, et->mode,
                                                   raw.data, raw.size, &et->oid);
                gp_raw_object_free(&raw);
                if (err != GP_OK) goto cleanup;
            } else {
                /* Deleted by theirs -> remove from workdir */
                gp_buf abs_path = GP_BUF_INIT;
                if (gp_path_join(&abs_path, repo->workdir, path) == GP_OK && gp_fs_is_file(abs_path.data)) {
                    (void)gp_fs_remove(abs_path.data);
                }
                gp_buf_free(&abs_path);
            }
        } else if (eo && et) {
            /* Both sides modified/added differently -> 3-way line merge */
            gp_raw_object rb = { GP_OBJ_INVALID, NULL, 0 };
            gp_raw_object ro = { GP_OBJ_INVALID, NULL, 0 };
            gp_raw_object rt = { GP_OBJ_INVALID, NULL, 0 };
            gp_buf merged = GP_BUF_INIT;
            bool file_conflict = false;

            if (eb) {
                err = gp_odb_read(repo->objects_dir, &eb->oid, &rb);
                if (err != GP_OK) goto cleanup;
            }
            err = gp_odb_read(repo->objects_dir, &eo->oid, &ro);
            if (err != GP_OK) { gp_raw_object_free(&rb); goto cleanup; }
            err = gp_odb_read(repo->objects_dir, &et->oid, &rt);
            if (err != GP_OK) { gp_raw_object_free(&rb); gp_raw_object_free(&ro); goto cleanup; }

            err = gp_merge_text_3way(
                rb.data ? (const char *)rb.data : "", rb.size,
                (const char *)ro.data, ro.size,
                (const char *)rt.data, rt.size,
                their_rev, &merged, &file_conflict
            );
            gp_raw_object_free(&rb);
            gp_raw_object_free(&ro);
            gp_raw_object_free(&rt);
            if (err != GP_OK) { gp_buf_free(&merged); goto cleanup; }

            if (!file_conflict) {
                err = gp_merge_write_workdir_entry(repo, &idx_merged, path, eo->mode,
                                                   merged.data ? merged.data : "", merged.len, NULL);
            } else {
                gp_buf abs_path = GP_BUF_INIT;
                any_conflict = true;
                err = gp_path_join(&abs_path, repo->workdir, path);
                if (err == GP_OK) {
                    err = gp_fs_write_file(abs_path.data, merged.data ? merged.data : "", merged.len, 0644);
                }
                gp_buf_free(&abs_path);
                if (err == GP_OK && eb) err = gp_merge_add_stage(&idx_merged, eb, 1);
                if (err == GP_OK)       err = gp_merge_add_stage(&idx_merged, eo, 2);
                if (err == GP_OK)       err = gp_merge_add_stage(&idx_merged, et, 3);
            }
            gp_buf_free(&merged);
            if (err != GP_OK) goto cleanup;
        } else {
            /* Modify/delete conflict */
            any_conflict = true;
            if (eb) err = gp_merge_add_stage(&idx_merged, eb, 1);
            if (err == GP_OK && eo) err = gp_merge_add_stage(&idx_merged, eo, 2);
            if (err == GP_OK && et) err = gp_merge_add_stage(&idx_merged, et, 3);
            if (err != GP_OK) goto cleanup;
        }
    }

    err = gp_index_write(repo, &idx_merged);
    if (err != GP_OK) goto cleanup;

    if (any_conflict) {
        gp_buf mh_path = GP_BUF_INIT;
        gp_buf mm_path = GP_BUF_INIT;
        char hex_line[GP_OID_HEX_SIZE + 1];

        gp_oid_to_hex(&their_oid, hex_line);
        hex_line[40] = '\n';
        hex_line[41] = '\0';

        if (gp_path_join(&mh_path, repo->git_dir, "MERGE_HEAD") == GP_OK) {
            (void)gp_fs_write_file(mh_path.data, hex_line, 41, 0644);
        }
        if (gp_path_join(&mm_path, repo->git_dir, "MERGE_MSG") == GP_OK) {
            gp_buf msg = GP_BUF_INIT;
            if (message) {
                (void)gp_buf_printf(&msg, "%s\n", message);
            } else {
                (void)gp_buf_printf(&msg, "Merge branch '%s'\n", their_rev);
            }
            (void)gp_fs_write_file(mm_path.data, msg.data, msg.len, 0644);
            gp_buf_free(&msg);
        }
        gp_buf_free(&mh_path);
        gp_buf_free(&mm_path);

        if (out_status) *out_status = GP_MERGE_CONFLICT;
        err = gp_set_error(GP_ERR_CONFLICT, "merge resulted in conflicts");
        goto cleanup;
    }

    /* Clean 3-way merge -> write 2-parent merge commit */
    {
        gp_oid tree_oid, merge_commit_oid;
        gp_oid parents[2];
        gp_commit_obj mc;
        gp_config cfg;
        gp_buf msg = GP_BUF_INIT;
        uint8_t *raw = NULL;
        size_t raw_len = 0;
        gp_ref head_ref;

        memset(&mc, 0, sizeof(mc));
        memset(&head_ref, 0, sizeof(head_ref));
        gp_config_init(&cfg);
        (void)gp_repo_load_config(repo, &cfg);

        err = gp_index_write_tree(repo, &idx_merged, &tree_oid);
        if (err != GP_OK) { gp_config_free(&cfg); goto cleanup; }

        parents[0] = head_oid;
        parents[1] = their_oid;
        mc.tree = tree_oid;
        mc.parents = parents;
        mc.parent_count = 2;

        mc.author.name = (author && author->name) ? author->name
                       : (char *)gp_config_get(&cfg, "user", NULL, "name");
        mc.author.email = (author && author->email) ? author->email
                        : (char *)gp_config_get(&cfg, "user", NULL, "email");
        mc.author.time = (author && author->time != 0) ? author->time : gp_time_now_utc();
        mc.author.tz_offset_minutes = author ? author->tz_offset_minutes : 0;

        if (!mc.author.name || !mc.author.email) {
            gp_config_free(&cfg);
            err = gp_set_error(GP_ERR_INVALID_ARG, "author name/email required for merge commit");
            goto cleanup;
        }

        if (committer && committer->name && committer->email) {
            mc.committer = *committer;
            if (mc.committer.time == 0) mc.committer.time = gp_time_now_utc();
        } else {
            mc.committer = mc.author;
        }

        if (message && message[0] != '\0') {
            size_t ml = strlen(message);
            err = gp_buf_put(&msg, message, ml);
            if (err == GP_OK && message[ml - 1] != '\n') err = gp_buf_putc(&msg, '\n');
        } else {
            err = gp_buf_printf(&msg, "Merge '%s'\n", their_rev);
        }
        if (err == GP_OK) {
            mc.message = msg.data;
            err = gp_commit_serialize(&mc, &raw, &raw_len);
        }
        if (err == GP_OK) {
            err = gp_odb_write(repo->objects_dir, GP_OBJ_COMMIT, raw, raw_len, &merge_commit_oid);
        }
        if (err == GP_OK) {
            err = gp_ref_lookup(repo, "HEAD", &head_ref);
        }
        if (err == GP_OK) {
            if (head_ref.type == GP_REF_SYMBOLIC) {
                err = gp_ref_write_direct(repo, head_ref.symref_target, &merge_commit_oid,
                                          "merge: committed", &mc.committer);
            } else {
                err = gp_ref_write_direct(repo, "HEAD", &merge_commit_oid,
                                          "merge: committed", &mc.committer);
            }
        }

        free(raw);
        gp_buf_free(&msg);
        gp_ref_free(&head_ref);
        gp_config_free(&cfg);

        if (err == GP_OK) {
            if (out_status) *out_status = GP_MERGE_COMMITTED;
            if (out_commit_oid) *out_commit_oid = merge_commit_oid;
        }
    }

cleanup:
    free(all_paths);
    gp_commit_free(&cm_head);
    gp_commit_free(&cm_theirs);
    gp_commit_free(&cm_base);
    gp_index_free(&idx_base);
    gp_index_free(&idx_ours);
    gp_index_free(&idx_theirs);
    gp_index_free(&idx_merged);
    return err;
}
