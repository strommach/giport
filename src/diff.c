#include "gitport/diff.h"
#include "gitport/index.h"
#include "gitport/ref.h"
#include "internal/buf.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"

#include <stdlib.h>
#include <string.h>

typedef struct gp_line_slice {
    const char *ptr;
    size_t      len;
} gp_line_slice;

static char *gp_diff_strndup(const char *s, size_t n) {
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    if (n > 0) memcpy(copy, s, n);
    copy[n] = '\0';
    return copy;
}

static bool gp_is_binary_buf(const char *data, size_t len) {
    size_t check = len < 8000 ? len : 8000;
    return check > 0 && memchr(data, '\0', check) != NULL;
}

static gp_error_t gp_split_lines(const char *text, size_t len, gp_line_slice **out, size_t *out_count) {
    gp_line_slice *arr = NULL;
    size_t count = 0, cap = 0;
    size_t pos = 0;

    *out = NULL;
    *out_count = 0;
    if (len == 0) return GP_OK;

    while (pos < len) {
        const char *nl = (const char *)memchr(text + pos, '\n', len - pos);
        size_t line_len = nl ? (size_t)(nl - (text + pos)) : (len - pos);
        if (count == cap) {
            size_t new_cap = cap ? cap * 2 : 32;
            gp_line_slice *tmp = (gp_line_slice *)realloc(arr, new_cap * sizeof(gp_line_slice));
            if (!tmp) {
                free(arr);
                return gp_set_error(GP_ERR_NOMEM, "out of memory splitting diff lines");
            }
            arr = tmp;
            cap = new_cap;
        }
        arr[count].ptr = text + pos;
        arr[count].len = line_len;
        count++;
        pos = nl ? (size_t)((nl - text) + 1) : len;
    }

    *out = arr;
    *out_count = count;
    return GP_OK;
}

static bool gp_lines_equal(const gp_line_slice *a, const gp_line_slice *b) {
    return a->len == b->len && (a->len == 0 || memcmp(a->ptr, b->ptr, a->len) == 0);
}

GP_API void gp_diff_lines_free(gp_diff_line *lines, size_t count) {
    size_t i;
    if (!lines) return;
    for (i = 0; i < count; i++) {
        free(lines[i].text);
    }
    free(lines);
}

GP_API void gp_diff_free(gp_diff *diff) {
    size_t i;
    if (!diff) return;
    for (i = 0; i < diff->count; i++) {
        free(diff->files[i].path);
        gp_diff_lines_free(diff->files[i].lines, diff->files[i].line_count);
    }
    free(diff->files);
    diff->files = NULL;
    diff->count = 0;
    diff->cap = 0;
}

static gp_error_t gp_push_diff_line(
    gp_diff_line **arr,
    size_t        *count,
    size_t        *cap,
    gp_diff_line_origin_t origin,
    size_t         old_lineno,
    size_t         new_lineno,
    const gp_line_slice *slice
) {
    if (*count == *cap) {
        size_t new_cap = *cap ? (*cap) * 2 : 64;
        gp_diff_line *tmp = (gp_diff_line *)realloc(*arr, new_cap * sizeof(gp_diff_line));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing diff lines");
        *arr = tmp;
        *cap = new_cap;
    }
    (*arr)[*count].origin = origin;
    (*arr)[*count].old_lineno = old_lineno;
    (*arr)[*count].new_lineno = new_lineno;
    (*arr)[*count].text = gp_diff_strndup(slice->ptr, slice->len);
    (*arr)[*count].len = slice->len;
    if (!(*arr)[*count].text) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying diff line");
    }
    (*count)++;
    return GP_OK;
}

/* Myers O(ND) shortest edit script on middle slices a[0..n) and b[0..m) */
GP_API gp_error_t gp_diff_buffers(
    const char    *old_text,
    size_t         old_len,
    const char    *new_text,
    size_t         new_len,
    gp_diff_line **out_lines,
    size_t        *out_count
) {
    gp_line_slice *a = NULL, *b = NULL;
    size_t a_count = 0, b_count = 0;
    size_t prefix = 0, suffix = 0;
    gp_diff_line *res = NULL;
    size_t res_count = 0, res_cap = 0;
    size_t i;
    gp_error_t err = GP_OK;

    if (!out_lines || !out_count || (old_len > 0 && !old_text) || (new_len > 0 && !new_text)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_buffers arguments");
    }
    *out_lines = NULL;
    *out_count = 0;

    err = gp_split_lines(old_text, old_len, &a, &a_count);
    if (err != GP_OK) goto cleanup;
    err = gp_split_lines(new_text, new_len, &b, &b_count);
    if (err != GP_OK) goto cleanup;

    /* Common prefix */
    while (prefix < a_count && prefix < b_count && gp_lines_equal(&a[prefix], &b[prefix])) {
        prefix++;
    }
    /* Common suffix */
    while (suffix < (a_count - prefix) && suffix < (b_count - prefix) &&
           gp_lines_equal(&a[a_count - 1 - suffix], &b[b_count - 1 - suffix])) {
        suffix++;
    }

    /* Emit common prefix */
    for (i = 0; i < prefix; i++) {
        err = gp_push_diff_line(&res, &res_count, &res_cap,
                                GP_DIFF_LINE_CONTEXT, i + 1, i + 1, &a[i]);
        if (err != GP_OK) goto cleanup;
    }

    /* Myers O(ND) on middle slice */
    {
        size_t n = a_count - prefix - suffix;
        size_t m = b_count - prefix - suffix;
        const gp_line_slice *am = a + prefix;
        const gp_line_slice *bm = b + prefix;

        if (n == 0) {
            for (i = 0; i < m; i++) {
                err = gp_push_diff_line(&res, &res_count, &res_cap,
                                        GP_DIFF_LINE_ADDITION, 0, prefix + i + 1, &bm[i]);
                if (err != GP_OK) goto cleanup;
            }
        } else if (m == 0) {
            for (i = 0; i < n; i++) {
                err = gp_push_diff_line(&res, &res_count, &res_cap,
                                        GP_DIFF_LINE_DELETION, prefix + i + 1, 0, &am[i]);
                if (err != GP_OK) goto cleanup;
            }
        } else {
            int max_d = (int)(n + m);
            int v_size = 2 * max_d + 1;
            int offset = max_d;
            int *v = (int *)calloc((size_t)v_size, sizeof(int));
            int **trace = (int **)calloc((size_t)(max_d + 1), sizeof(int *));
            int found_d = -1;
            int d;

            if (!v || !trace) {
                free(v);
                free(trace);
                err = gp_set_error(GP_ERR_NOMEM, "out of memory in Myers diff");
                goto cleanup;
            }

            for (d = 0; d <= max_d; d++) {
                int k;
                trace[d] = (int *)malloc((size_t)v_size * sizeof(int));
                if (!trace[d]) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory saving Myers trace");
                    break;
                }
                memcpy(trace[d], v, (size_t)v_size * sizeof(int));

                for (k = -d; k <= d; k += 2) {
                    int x, y;
                    if (k == -d || (k != d && v[offset + k - 1] < v[offset + k + 1])) {
                        x = v[offset + k + 1]; /* down (insertion) */
                    } else {
                        x = v[offset + k - 1] + 1; /* right (deletion) */
                    }
                    y = x - k;
                    while (x < (int)n && y < (int)m && gp_lines_equal(&am[x], &bm[y])) {
                        x++;
                        y++;
                    }
                    v[offset + k] = x;
                    if (x >= (int)n && y >= (int)m) {
                        found_d = d;
                        break;
                    }
                }
                if (found_d >= 0) break;
            }

            if (err == GP_OK && found_d >= 0) {
                /* Backtrack edit steps in reverse */
                typedef struct gp_step {
                    gp_diff_line_origin_t op;
                    int x;
                    int y;
                } gp_step;

                gp_step *steps = NULL;
                size_t s_count = 0, s_cap = 0;
                int x = (int)n;
                int y = (int)m;

                for (d = found_d; d >= 0; d--) {
                    int *vd = trace[d];
                    int k = x - y;
                    int prev_k, prev_x, prev_y;

                    if (d == 0) {
                        prev_x = 0;
                        prev_y = 0;
                    } else {
                        if (k == -d || (k != d && vd[offset + k - 1] < vd[offset + k + 1])) {
                            prev_k = k + 1;
                        } else {
                            prev_k = k - 1;
                        }
                        prev_x = vd[offset + prev_k];
                        prev_y = prev_x - prev_k;
                    }

                    while (x > prev_x && y > prev_y) {
                        x--;
                        y--;
                        if (s_count == s_cap) {
                            size_t nc = s_cap ? s_cap * 2 : 64;
                            gp_step *tmp = (gp_step *)realloc(steps, nc * sizeof(gp_step));
                            if (!tmp) { err = gp_set_error(GP_ERR_NOMEM, "oom"); break; }
                            steps = tmp; s_cap = nc;
                        }
                        steps[s_count].op = GP_DIFF_LINE_CONTEXT;
                        steps[s_count].x = x;
                        steps[s_count].y = y;
                        s_count++;
                    }
                    if (err != GP_OK) break;

                    if (d > 0) {
                        if (s_count == s_cap) {
                            size_t nc = s_cap ? s_cap * 2 : 64;
                            gp_step *tmp = (gp_step *)realloc(steps, nc * sizeof(gp_step));
                            if (!tmp) { err = gp_set_error(GP_ERR_NOMEM, "oom"); break; }
                            steps = tmp; s_cap = nc;
                        }
                        if (x == prev_x) {
                            y--;
                            steps[s_count].op = GP_DIFF_LINE_ADDITION;
                            steps[s_count].x = x;
                            steps[s_count].y = y;
                        } else {
                            x--;
                            steps[s_count].op = GP_DIFF_LINE_DELETION;
                            steps[s_count].x = x;
                            steps[s_count].y = y;
                        }
                        s_count++;
                    }
                }

                if (err == GP_OK) {
                    for (i = s_count; i > 0; i--) {
                        const gp_step *st = &steps[i - 1];
                        if (st->op == GP_DIFF_LINE_CONTEXT) {
                            err = gp_push_diff_line(&res, &res_count, &res_cap,
                                                    GP_DIFF_LINE_CONTEXT,
                                                    prefix + (size_t)st->x + 1,
                                                    prefix + (size_t)st->y + 1,
                                                    &am[st->x]);
                        } else if (st->op == GP_DIFF_LINE_DELETION) {
                            err = gp_push_diff_line(&res, &res_count, &res_cap,
                                                    GP_DIFF_LINE_DELETION,
                                                    prefix + (size_t)st->x + 1, 0,
                                                    &am[st->x]);
                        } else {
                            err = gp_push_diff_line(&res, &res_count, &res_cap,
                                                    GP_DIFF_LINE_ADDITION,
                                                    0, prefix + (size_t)st->y + 1,
                                                    &bm[st->y]);
                        }
                        if (err != GP_OK) break;
                    }
                }
                free(steps);
            }

            for (d = 0; d <= max_d; d++) free(trace[d]);
            free(trace);
            free(v);
            if (err != GP_OK) goto cleanup;
        }
    }

    /* Emit common suffix */
    for (i = 0; i < suffix; i++) {
        size_t ai = a_count - suffix + i;
        size_t bi = b_count - suffix + i;
        err = gp_push_diff_line(&res, &res_count, &res_cap,
                                GP_DIFF_LINE_CONTEXT, ai + 1, bi + 1, &a[ai]);
        if (err != GP_OK) goto cleanup;
    }

    *out_lines = res;
    *out_count = res_count;
    res = NULL;

cleanup:
    free(a);
    free(b);
    if (res) gp_diff_lines_free(res, res_count);
    return err;
}

static gp_error_t gp_diff_add_file(
    gp_diff             *diff,
    const char          *path,
    gp_diff_delta_type_t type,
    const gp_oid        *old_oid,
    uint32_t             old_mode,
    const char          *old_data,
    size_t               old_len,
    const gp_oid        *new_oid,
    uint32_t             new_mode,
    const char          *new_data,
    size_t               new_len
) {
    gp_diff_file *f;
    gp_error_t err;

    if (diff->count == diff->cap) {
        size_t new_cap = diff->cap ? diff->cap * 2 : 16;
        gp_diff_file *tmp = (gp_diff_file *)realloc(diff->files, new_cap * sizeof(gp_diff_file));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing diff file list");
        diff->files = tmp;
        diff->cap = new_cap;
    }

    f = &diff->files[diff->count];
    memset(f, 0, sizeof(*f));
    f->path = gp_diff_strndup(path, strlen(path));
    if (!f->path) return gp_set_error(GP_ERR_NOMEM, "out of memory copying diff path");

    f->type = type;
    if (old_oid) f->old_oid = *old_oid;
    if (new_oid) f->new_oid = *new_oid;
    f->old_mode = old_mode;
    f->new_mode = new_mode;
    f->is_binary = gp_is_binary_buf(old_data, old_len) || gp_is_binary_buf(new_data, new_len);

    if (!f->is_binary) {
        err = gp_diff_buffers(old_data, old_len, new_data, new_len, &f->lines, &f->line_count);
        if (err != GP_OK) {
            free(f->path);
            return err;
        }
    }

    diff->count++;
    return GP_OK;
}

static gp_error_t gp_diff_two_indices(
    const gp_repo  *repo,
    const gp_index *old_idx,
    const gp_index *new_idx,
    gp_diff        *out_diff
) {
    size_t i = 0, j = 0;
    gp_error_t err = GP_OK;

    memset(out_diff, 0, sizeof(*out_diff));

    while (i < old_idx->count || j < new_idx->count) {
        int cmp;
        if (i < old_idx->count && GP_INDEX_STAGE(&old_idx->entries[i]) != 0) { i++; continue; }
        if (j < new_idx->count && GP_INDEX_STAGE(&new_idx->entries[j]) != 0) { j++; continue; }

        if (i >= old_idx->count) {
            cmp = 1;
        } else if (j >= new_idx->count) {
            cmp = -1;
        } else {
            cmp = strcmp(old_idx->entries[i].path, new_idx->entries[j].path);
        }

        if (cmp < 0) {
            /* Deleted */
            const gp_index_entry *oe = &old_idx->entries[i++];
            gp_raw_object raw;
            err = gp_odb_read(repo->objects_dir, &oe->oid, &raw);
            if (err != GP_OK) break;
            err = gp_diff_add_file(out_diff, oe->path, GP_DELTA_DELETED,
                                   &oe->oid, oe->mode, (const char *)raw.data, raw.size,
                                   NULL, 0, "", 0);
            gp_raw_object_free(&raw);
            if (err != GP_OK) break;
        } else if (cmp > 0) {
            /* Added */
            const gp_index_entry *ne = &new_idx->entries[j++];
            gp_raw_object raw;
            err = gp_odb_read(repo->objects_dir, &ne->oid, &raw);
            if (err != GP_OK) break;
            err = gp_diff_add_file(out_diff, ne->path, GP_DELTA_ADDED,
                                   NULL, 0, "", 0,
                                   &ne->oid, ne->mode, (const char *)raw.data, raw.size);
            gp_raw_object_free(&raw);
            if (err != GP_OK) break;
        } else {
            /* Present in both */
            const gp_index_entry *oe = &old_idx->entries[i++];
            const gp_index_entry *ne = &new_idx->entries[j++];
            if (!gp_oid_equal(&oe->oid, &ne->oid) || oe->mode != ne->mode) {
                gp_raw_object oraw, nraw;
                err = gp_odb_read(repo->objects_dir, &oe->oid, &oraw);
                if (err != GP_OK) break;
                err = gp_odb_read(repo->objects_dir, &ne->oid, &nraw);
                if (err != GP_OK) {
                    gp_raw_object_free(&oraw);
                    break;
                }
                err = gp_diff_add_file(out_diff, oe->path, GP_DELTA_MODIFIED,
                                       &oe->oid, oe->mode, (const char *)oraw.data, oraw.size,
                                       &ne->oid, ne->mode, (const char *)nraw.data, nraw.size);
                gp_raw_object_free(&oraw);
                gp_raw_object_free(&nraw);
                if (err != GP_OK) break;
            }
        }
    }

    if (err != GP_OK) {
        gp_diff_free(out_diff);
    }
    return err;
}

GP_API gp_error_t gp_diff_trees(
    const gp_repo *repo,
    const gp_oid  *old_tree_oid,
    const gp_oid  *new_tree_oid,
    gp_diff       *out_diff
) {
    gp_index old_idx, new_idx;
    gp_error_t err = GP_OK;

    if (!repo || !out_diff) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_trees arguments");
    }

    gp_index_init(&old_idx);
    gp_index_init(&new_idx);

    if (old_tree_oid) {
        err = gp_index_read_tree(repo, old_tree_oid, &old_idx);
        if (err != GP_OK) goto cleanup;
    }
    if (new_tree_oid) {
        err = gp_index_read_tree(repo, new_tree_oid, &new_idx);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_diff_two_indices(repo, &old_idx, &new_idx, out_diff);

cleanup:
    gp_index_free(&old_idx);
    gp_index_free(&new_idx);
    return err;
}

GP_API gp_error_t gp_diff_head_to_index(const gp_repo *repo, gp_diff *out_diff) {
    gp_index head_idx, idx;
    gp_oid head_oid;
    gp_error_t err = GP_OK;

    if (!repo || !out_diff) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_head_to_index arguments");
    }

    gp_index_init(&head_idx);
    gp_index_init(&idx);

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

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    err = gp_diff_two_indices(repo, &head_idx, &idx, out_diff);

cleanup:
    gp_index_free(&head_idx);
    gp_index_free(&idx);
    return err;
}

GP_API gp_error_t gp_diff_index_to_workdir(const gp_repo *repo, gp_diff *out_diff) {
    gp_index idx;
    size_t i;
    gp_error_t err = GP_OK;

    if (!repo || !out_diff) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_index_to_workdir arguments");
    }
    if (repo->is_bare || !repo->workdir) {
        return gp_set_error(GP_ERR_INVALID_ARG, "cannot diff workdir on a bare repository");
    }

    memset(out_diff, 0, sizeof(*out_diff));
    gp_index_init(&idx);

    err = gp_index_read(repo, &idx);
    if (err != GP_OK) goto cleanup;

    for (i = 0; i < idx.count; i++) {
        const gp_index_entry *ie = &idx.entries[i];
        gp_buf abs_path = GP_BUF_INIT;
        gp_buf wt_data = GP_BUF_INIT;
        gp_stat_info st;

        if (GP_INDEX_STAGE(ie) != 0) continue;

        err = gp_path_join(&abs_path, repo->workdir, ie->path);
        if (err != GP_OK) {
            gp_buf_free(&abs_path);
            goto cleanup;
        }

        if (gp_fs_stat(abs_path.data, &st) != GP_OK || (!st.is_file && !st.is_symlink)) {
            gp_raw_object oraw;
            err = gp_odb_read(repo->objects_dir, &ie->oid, &oraw);
            if (err == GP_OK) {
                err = gp_diff_add_file(out_diff, ie->path, GP_DELTA_DELETED,
                                       &ie->oid, ie->mode, (const char *)oraw.data, oraw.size,
                                       NULL, 0, "", 0);
                gp_raw_object_free(&oraw);
            }
        } else {
            gp_oid wt_oid;
            err = gp_fs_read_file(abs_path.data, &wt_data);
            if (err == GP_OK) {
                err = gp_odb_hash(GP_OBJ_BLOB, wt_data.data, wt_data.len, &wt_oid);
            }
            if (err == GP_OK && !gp_oid_equal(&wt_oid, &ie->oid)) {
                gp_raw_object oraw;
                err = gp_odb_read(repo->objects_dir, &ie->oid, &oraw);
                if (err == GP_OK) {
                    uint32_t new_mode = st.is_exec ? GP_MODE_EXEC : GP_MODE_BLOB;
                    err = gp_diff_add_file(out_diff, ie->path, GP_DELTA_MODIFIED,
                                           &ie->oid, ie->mode, (const char *)oraw.data, oraw.size,
                                           &wt_oid, new_mode, wt_data.data, wt_data.len);
                    gp_raw_object_free(&oraw);
                }
            }
        }

        gp_buf_free(&abs_path);
        gp_buf_free(&wt_data);
        if (err != GP_OK) goto cleanup;
    }

cleanup:
    gp_index_free(&idx);
    if (err != GP_OK) {
        gp_diff_free(out_diff);
    }
    return err;
}

GP_API gp_error_t gp_diff_format_unified(
    const gp_diff *diff,
    size_t         context_lines,
    char         **out_text
) {
    gp_buf buf = GP_BUF_INIT;
    size_t fi;
    gp_error_t err = GP_OK;

    if (!diff || !out_text) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid diff_format_unified arguments");
    }

    for (fi = 0; fi < diff->count; fi++) {
        const gp_diff_file *f = &diff->files[fi];
        size_t i = 0;

        err = gp_buf_printf(&buf, "diff --git a/%s b/%s\n", f->path, f->path);
        if (err != GP_OK) goto fail;

        if (f->is_binary) {
            err = gp_buf_printf(&buf, "Binary files a/%s and b/%s differ\n", f->path, f->path);
            if (err != GP_OK) goto fail;
            continue;
        }

        if (f->type == GP_DELTA_ADDED) {
            err = gp_buf_printf(&buf, "--- /dev/null\n+++ b/%s\n", f->path);
        } else if (f->type == GP_DELTA_DELETED) {
            err = gp_buf_printf(&buf, "--- a/%s\n+++ /dev/null\n", f->path);
        } else {
            err = gp_buf_printf(&buf, "--- a/%s\n+++ b/%s\n", f->path, f->path);
        }
        if (err != GP_OK) goto fail;

        /* Group changed lines into unified diff hunks */
        while (i < f->line_count) {
            size_t hunk_start, hunk_end, k;
            size_t old_start = 0, old_count = 0, new_start = 0, new_count = 0;

            if (f->lines[i].origin == GP_DIFF_LINE_CONTEXT) {
                i++;
                continue;
            }

            hunk_start = (i > context_lines) ? (i - context_lines) : 0;
            hunk_end = i + 1;
            while (hunk_end < f->line_count) {
                if (f->lines[hunk_end].origin != GP_DIFF_LINE_CONTEXT) {
                    hunk_end++;
                } else {
                    /* Look ahead up to 2*context_lines for another change to merge hunks */
                    size_t look = hunk_end;
                    size_t ctx_run = 0;
                    bool another_change = false;
                    while (look < f->line_count && ctx_run < context_lines * 2) {
                        if (f->lines[look].origin != GP_DIFF_LINE_CONTEXT) {
                            another_change = true;
                            break;
                        }
                        look++;
                        ctx_run++;
                    }
                    if (another_change) {
                        hunk_end = look + 1;
                    } else {
                        size_t tail = (hunk_end + context_lines <= f->line_count)
                                      ? (hunk_end + context_lines) : f->line_count;
                        hunk_end = tail;
                        break;
                    }
                }
            }

            for (k = hunk_start; k < hunk_end; k++) {
                const gp_diff_line *ln = &f->lines[k];
                if (ln->origin != GP_DIFF_LINE_ADDITION) {
                    if (old_count == 0) old_start = ln->old_lineno;
                    old_count++;
                }
                if (ln->origin != GP_DIFF_LINE_DELETION) {
                    if (new_count == 0) new_start = ln->new_lineno;
                    new_count++;
                }
            }

            err = gp_buf_printf(&buf, "@@ -%lu,%lu +%lu,%lu @@\n",
                                (unsigned long)old_start, (unsigned long)old_count,
                                (unsigned long)new_start, (unsigned long)new_count);
            if (err != GP_OK) goto fail;

            for (k = hunk_start; k < hunk_end; k++) {
                const gp_diff_line *ln = &f->lines[k];
                err = gp_buf_putc(&buf, (char)ln->origin);
                if (err != GP_OK) goto fail;
                err = gp_buf_put(&buf, ln->text, ln->len);
                if (err != GP_OK) goto fail;
                err = gp_buf_putc(&buf, '\n');
                if (err != GP_OK) goto fail;
            }

            i = hunk_end;
        }
    }

    *out_text = gp_buf_detach(&buf, NULL);
    if (!*out_text) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing unified diff");
    }
    return GP_OK;

fail:
    gp_buf_free(&buf);
    return err;
}
