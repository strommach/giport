#include "gitport/index.h"
#include "internal/buf.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"
#include "internal/sha1.h"

#include <stdlib.h>
#include <string.h>

static uint16_t gp_idx_be16(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static uint32_t gp_idx_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] <<  8) |
           ((uint32_t)p[3]);
}

static void gp_idx_put_be16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)((v >> 8) & 0xFFu);
    p[1] = (uint8_t)( v       & 0xFFu);
}

static void gp_idx_put_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)((v >> 24) & 0xFFu);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >>  8) & 0xFFu);
    p[3] = (uint8_t)( v        & 0xFFu);
}

static char *gp_idx_strdup(const char *s) {
    size_t n = strlen(s);
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

static int gp_idx_entry_cmp(const void *va, const void *vb) {
    const gp_index_entry *a = (const gp_index_entry *)va;
    const gp_index_entry *b = (const gp_index_entry *)vb;
    int cmp = strcmp(a->path, b->path);
    if (cmp != 0) return cmp;
    return (int)GP_INDEX_STAGE(a) - (int)GP_INDEX_STAGE(b);
}

GP_API void gp_index_init(gp_index *idx) {
    if (!idx) return;
    idx->entries = NULL;
    idx->count = 0;
    idx->cap = 0;
}

GP_API void gp_index_free(gp_index *idx) {
    size_t i;
    if (!idx) return;
    for (i = 0; i < idx->count; i++) {
        free(idx->entries[i].path);
    }
    free(idx->entries);
    idx->entries = NULL;
    idx->count = 0;
    idx->cap = 0;
}

GP_API gp_error_t gp_index_read(const gp_repo *repo, gp_index *idx) {
    gp_buf path = GP_BUF_INIT;
    gp_buf raw = GP_BUF_INIT;
    const uint8_t *data;
    size_t len, pos;
    uint32_t version, count, i;
    gp_oid computed_sha;
    gp_error_t err = GP_OK;

    if (!repo || !idx) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_read arguments");
    }

    gp_index_init(idx);
    err = gp_path_join(&path, repo->git_dir, "index");
    if (err != GP_OK) goto cleanup;

    if (!gp_fs_is_file(path.data)) {
        err = GP_OK;
        goto cleanup;
    }

    err = gp_fs_read_file(path.data, &raw);
    if (err != GP_OK) goto cleanup;

    data = (const uint8_t *)raw.data;
    len = raw.len;

    /* Minimum size: 12-byte header + 20-byte SHA-1 trailer */
    if (len < 32 || memcmp(data, "DIRC", 4) != 0) {
        err = gp_set_error(GP_ERR_CORRUPT, "invalid git index header");
        goto cleanup;
    }

    /* Verify trailing SHA-1 checksum */
    gp_sha1_compute(data, len - 20, &computed_sha);
    if (memcmp(computed_sha.raw, data + len - 20, 20) != 0) {
        err = gp_set_error(GP_ERR_CORRUPT, "git index SHA-1 checksum mismatch");
        goto cleanup;
    }

    version = gp_idx_be32(data + 4);
    if (version != 2u && version != 3u) {
        err = gp_set_error(GP_ERR_UNSUPPORTED, "unsupported git index version %u", version);
        goto cleanup;
    }

    count = gp_idx_be32(data + 8);
    pos = 12;

    if (count > 0) {
        idx->entries = (gp_index_entry *)calloc(count, sizeof(gp_index_entry));
        if (!idx->entries) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory allocating index entries");
            goto cleanup;
        }
        idx->cap = count;
    }

    for (i = 0; i < count; i++) {
        size_t entry_start = pos;
        gp_index_entry *e = &idx->entries[i];
        const uint8_t *nul;
        size_t name_len;
        size_t entry_len;

        if (pos + 62 > len - 20) {
            err = gp_set_error(GP_ERR_CORRUPT, "truncated git index entry");
            gp_index_free(idx);
            goto cleanup;
        }

        e->ctime_sec  = gp_idx_be32(data + pos + 0);
        e->ctime_nsec = gp_idx_be32(data + pos + 4);
        e->mtime_sec  = gp_idx_be32(data + pos + 8);
        e->mtime_nsec = gp_idx_be32(data + pos + 12);
        e->dev        = gp_idx_be32(data + pos + 16);
        e->ino        = gp_idx_be32(data + pos + 20);
        e->mode       = gp_idx_be32(data + pos + 24);
        e->uid        = gp_idx_be32(data + pos + 28);
        e->gid        = gp_idx_be32(data + pos + 32);
        e->file_size  = gp_idx_be32(data + pos + 36);
        memcpy(e->oid.raw, data + pos + 40, GP_OID_RAW_SIZE);
        e->flags      = gp_idx_be16(data + pos + 60);
        pos += 62;

        /* Version 3 extended flags */
        if (version >= 3u && (e->flags & 0x4000u)) {
            if (pos + 2 > len - 20) {
                err = gp_set_error(GP_ERR_CORRUPT, "truncated v3 extended flags");
                gp_index_free(idx);
                goto cleanup;
            }
            pos += 2;
        }

        nul = (const uint8_t *)memchr(data + pos, '\0', (len - 20) - pos);
        if (!nul) {
            err = gp_set_error(GP_ERR_CORRUPT, "unterminated path in git index");
            gp_index_free(idx);
            goto cleanup;
        }
        name_len = (size_t)(nul - (data + pos));
        e->path = (char *)malloc(name_len + 1);
        if (!e->path) {
            err = gp_set_error(GP_ERR_NOMEM, "out of memory copying index path");
            gp_index_free(idx);
            goto cleanup;
        }
        memcpy(e->path, data + pos, name_len);
        e->path[name_len] = '\0';
        idx->count++;

        /* Advance past NUL + 8-byte alignment padding */
        entry_len = (size_t)((nul + 1) - (data + entry_start));
        while ((entry_len & 7u) != 0) {
            entry_len++;
        }
        pos = entry_start + entry_len;
        if (pos > len - 20) {
            err = gp_set_error(GP_ERR_CORRUPT, "index entry padding overflows file");
            gp_index_free(idx);
            goto cleanup;
        }
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&raw);
    return err;
}

GP_API gp_error_t gp_index_write(const gp_repo *repo, const gp_index *idx) {
    gp_buf path = GP_BUF_INIT;
    gp_buf out = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    uint8_t hdr[12];
    gp_oid sha;
    size_t i;
    gp_error_t err;

    if (!repo || !idx) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_write arguments");
    }

    memcpy(hdr, "DIRC", 4);
    gp_idx_put_be32(hdr + 4, 2u); /* version 2 */
    gp_idx_put_be32(hdr + 8, (uint32_t)idx->count);
    err = gp_buf_put(&out, hdr, 12);
    if (err != GP_OK) goto cleanup;

    for (i = 0; i < idx->count; i++) {
        const gp_index_entry *e = &idx->entries[i];
        uint8_t fixed[62];
        size_t name_len = strlen(e->path);
        uint16_t name_flags = (name_len < 0x0FFFu) ? (uint16_t)name_len : 0x0FFFu;
        uint16_t stage_flags = (uint16_t)(e->flags & 0x3000u);
        uint16_t flags = (uint16_t)(stage_flags | name_flags);
        size_t raw_len = 62 + name_len + 1;
        size_t pad = (8u - (raw_len & 7u)) & 7u;
        uint8_t zeros[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

        gp_idx_put_be32(fixed + 0,  e->ctime_sec);
        gp_idx_put_be32(fixed + 4,  e->ctime_nsec);
        gp_idx_put_be32(fixed + 8,  e->mtime_sec);
        gp_idx_put_be32(fixed + 12, e->mtime_nsec);
        gp_idx_put_be32(fixed + 16, e->dev);
        gp_idx_put_be32(fixed + 20, e->ino);
        gp_idx_put_be32(fixed + 24, e->mode);
        gp_idx_put_be32(fixed + 28, e->uid);
        gp_idx_put_be32(fixed + 32, e->gid);
        gp_idx_put_be32(fixed + 36, e->file_size);
        memcpy(fixed + 40, e->oid.raw, GP_OID_RAW_SIZE);
        gp_idx_put_be16(fixed + 60, flags);

        err = gp_buf_put(&out, fixed, 62);
        if (err != GP_OK) goto cleanup;
        err = gp_buf_put(&out, e->path, name_len);
        if (err != GP_OK) goto cleanup;
        err = gp_buf_put(&out, zeros, 1 + pad);
        if (err != GP_OK) goto cleanup;
    }

    gp_sha1_compute(out.data, out.len, &sha);
    err = gp_buf_put(&out, sha.raw, GP_OID_RAW_SIZE);
    if (err != GP_OK) goto cleanup;

    err = gp_path_join(&path, repo->git_dir, "index");
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_acquire(&lock, path.data);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, out.data, out.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&out);
    return err;
}

GP_API const gp_index_entry *gp_index_find(const gp_index *idx, const char *path, uint8_t stage) {
    size_t i;
    if (!idx || !path) return NULL;
    for (i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].path, path) == 0 && GP_INDEX_STAGE(&idx->entries[i]) == stage) {
            return &idx->entries[i];
        }
    }
    return NULL;
}

GP_API gp_error_t gp_index_add_entry(gp_index *idx, const gp_index_entry *entry) {
    size_t i;
    uint8_t stage;
    char *path_copy;

    if (!idx || !entry || !entry->path || entry->path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_add_entry arguments");
    }

    stage = (uint8_t)GP_INDEX_STAGE(entry);

    /* If adding a stage-0 entry, clear any conflict stages (1..3) for the same path */
    if (stage == 0) {
        for (i = 0; i < idx->count; ) {
            if (strcmp(idx->entries[i].path, entry->path) == 0 && GP_INDEX_STAGE(&idx->entries[i]) != 0) {
                free(idx->entries[i].path);
                if (i + 1 < idx->count) {
                    memmove(&idx->entries[i], &idx->entries[i + 1],
                            (idx->count - i - 1) * sizeof(gp_index_entry));
                }
                idx->count--;
            } else {
                i++;
            }
        }
    }

    /* Replace existing entry with same (path, stage) */
    for (i = 0; i < idx->count; i++) {
        if (strcmp(idx->entries[i].path, entry->path) == 0 && GP_INDEX_STAGE(&idx->entries[i]) == stage) {
            char *old_path = idx->entries[i].path;
            idx->entries[i] = *entry;
            idx->entries[i].path = old_path;
            return GP_OK;
        }
    }

    if (idx->count == idx->cap) {
        size_t new_cap = idx->cap ? idx->cap * 2 : 32;
        gp_index_entry *tmp = (gp_index_entry *)realloc(idx->entries, new_cap * sizeof(gp_index_entry));
        if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing index");
        idx->entries = tmp;
        idx->cap = new_cap;
    }

    path_copy = gp_idx_strdup(entry->path);
    if (!path_copy) return gp_set_error(GP_ERR_NOMEM, "out of memory copying index path");

    idx->entries[idx->count] = *entry;
    idx->entries[idx->count].path = path_copy;
    idx->count++;

    qsort(idx->entries, idx->count, sizeof(gp_index_entry), gp_idx_entry_cmp);
    return GP_OK;
}

GP_API gp_error_t gp_index_remove(gp_index *idx, const char *path) {
    size_t i;
    bool removed = false;
    if (!idx || !path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_remove arguments");
    }

    for (i = 0; i < idx->count; ) {
        if (strcmp(idx->entries[i].path, path) == 0) {
            free(idx->entries[i].path);
            if (i + 1 < idx->count) {
                memmove(&idx->entries[i], &idx->entries[i + 1],
                        (idx->count - i - 1) * sizeof(gp_index_entry));
            }
            idx->count--;
            removed = true;
        } else {
            i++;
        }
    }
    return removed ? GP_OK : GP_ERR_NOT_FOUND;
}

GP_API bool gp_index_has_conflicts(const gp_index *idx) {
    size_t i;
    if (!idx) return false;
    for (i = 0; i < idx->count; i++) {
        if (GP_INDEX_STAGE(&idx->entries[i]) != 0) return true;
    }
    return false;
}

/* Recursively build a Git tree from sorted index entries sharing `prefix` */
static gp_error_t gp_build_tree_recursive(
    const gp_repo  *repo,
    const gp_index *idx,
    size_t         *cursor,
    const char     *prefix,
    size_t          prefix_len,
    gp_oid         *out_tree_oid
) {
    gp_tree tree;
    size_t cap = 0;
    uint8_t *raw = NULL;
    size_t raw_len = 0;
    gp_error_t err = GP_OK;

    memset(&tree, 0, sizeof(tree));

    while (*cursor < idx->count) {
        const gp_index_entry *e = &idx->entries[*cursor];
        const char *rel;
        const char *slash;
        gp_tree_entry te;

        if (prefix_len > 0) {
            if (strncmp(e->path, prefix, prefix_len) != 0) {
                break;
            }
        }
        rel = e->path + prefix_len;
        slash = strchr(rel, '/');

        if (tree.count == cap) {
            size_t new_cap = cap ? cap * 2 : 16;
            gp_tree_entry *tmp = (gp_tree_entry *)realloc(tree.entries, new_cap * sizeof(gp_tree_entry));
            if (!tmp) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory building tree");
                goto cleanup;
            }
            tree.entries = tmp;
            cap = new_cap;
        }

        if (!slash) {
            /* Direct file entry */
            te.mode = e->mode;
            te.name = gp_idx_strdup(rel);
            te.oid = e->oid;
            if (!te.name) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying tree entry");
                goto cleanup;
            }
            tree.entries[tree.count++] = te;
            (*cursor)++;
        } else {
            /* Subdirectory: build subtree recursively */
            size_t dir_len = (size_t)(slash - rel);
            gp_buf sub_prefix = GP_BUF_INIT;
            gp_oid sub_oid;

            err = gp_buf_put(&sub_prefix, e->path, prefix_len + dir_len + 1);
            if (err != GP_OK) {
                gp_buf_free(&sub_prefix);
                goto cleanup;
            }

            err = gp_build_tree_recursive(repo, idx, cursor, sub_prefix.data, sub_prefix.len, &sub_oid);
            gp_buf_free(&sub_prefix);
            if (err != GP_OK) goto cleanup;

            te.mode = GP_MODE_TREE;
            te.name = (char *)malloc(dir_len + 1);
            if (!te.name) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying dir name");
                goto cleanup;
            }
            memcpy(te.name, rel, dir_len);
            te.name[dir_len] = '\0';
            te.oid = sub_oid;
            tree.entries[tree.count++] = te;
        }
    }

    err = gp_tree_serialize(&tree, &raw, &raw_len);
    if (err != GP_OK) goto cleanup;
    err = gp_odb_write(repo->objects_dir, GP_OBJ_TREE, raw, raw_len, out_tree_oid);

cleanup:
    free(raw);
    gp_tree_free(&tree);
    return err;
}

GP_API gp_error_t gp_index_write_tree(const gp_repo *repo, const gp_index *idx, gp_oid *out_tree_oid) {
    size_t cursor = 0;
    if (!repo || !idx || !out_tree_oid) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_write_tree arguments");
    }
    if (gp_index_has_conflicts(idx)) {
        return gp_set_error(GP_ERR_CONFLICT, "cannot write tree while index has unresolved conflicts");
    }
    return gp_build_tree_recursive(repo, idx, &cursor, "", 0, out_tree_oid);
}

static gp_error_t gp_read_tree_recursive(
    const gp_repo *repo,
    const gp_oid  *tree_oid,
    const char    *prefix,
    gp_index      *idx
) {
    gp_raw_object raw;
    gp_tree tree;
    size_t i;
    gp_error_t err;

    err = gp_odb_read(repo->objects_dir, tree_oid, &raw);
    if (err != GP_OK) return err;
    if (raw.type != GP_OBJ_TREE) {
        gp_raw_object_free(&raw);
        return gp_set_error(GP_ERR_INVALID_ARG, "object is not a tree");
    }

    err = gp_tree_parse(raw.data, raw.size, &tree);
    gp_raw_object_free(&raw);
    if (err != GP_OK) return err;

    for (i = 0; i < tree.count; i++) {
        const gp_tree_entry *te = &tree.entries[i];
        gp_buf full = GP_BUF_INIT;
        if (prefix && prefix[0] != '\0') {
            err = gp_buf_printf(&full, "%s/%s", prefix, te->name);
        } else {
            err = gp_buf_puts(&full, te->name);
        }
        if (err != GP_OK) {
            gp_buf_free(&full);
            break;
        }

        if (te->mode == GP_MODE_TREE) {
            err = gp_read_tree_recursive(repo, &te->oid, full.data, idx);
        } else {
            gp_index_entry ie;
            memset(&ie, 0, sizeof(ie));
            ie.mode = te->mode;
            ie.oid = te->oid;
            ie.path = full.data;
            err = gp_index_add_entry(idx, &ie);
        }
        gp_buf_free(&full);
        if (err != GP_OK) break;
    }

    gp_tree_free(&tree);
    return err;
}

GP_API gp_error_t gp_index_read_tree(const gp_repo *repo, const gp_oid *tree_oid, gp_index *idx) {
    if (!repo || !tree_oid || !idx) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid index_read_tree arguments");
    }
    gp_index_free(idx);
    gp_index_init(idx);
    return gp_read_tree_recursive(repo, tree_oid, "", idx);
}
