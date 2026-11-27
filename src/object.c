#include "gitport/object.h"
#include "internal/buf.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *gp_strndup_local(const char *s, size_t n) {
    char *copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    if (n > 0) memcpy(copy, s, n);
    copy[n] = '\0';
    return copy;
}

GP_API void gp_signature_free(gp_signature *sig) {
    if (!sig) return;
    free(sig->name);
    free(sig->email);
    sig->name = NULL;
    sig->email = NULL;
    sig->time = 0;
    sig->tz_offset_minutes = 0;
}

static gp_error_t gp_parse_signature(const char *line, size_t len, gp_signature *out) {
    const char *lt = NULL;
    const char *gt = NULL;
    const char *p;
    size_t name_len, email_len;
    const char *ts_start;
    char *endptr = NULL;
    long long ts_val;
    int tz_sign = 1;
    int tz_hh = 0, tz_mm = 0;

    memset(out, 0, sizeof(*out));

    /* Find '<' and '>' delimiting email */
    for (p = line; p < line + len; p++) {
        if (*p == '<' && !lt) {
            lt = p;
        } else if (*p == '>' && lt) {
            gt = p;
            break;
        }
    }
    if (!lt || !gt || gt <= lt) {
        return gp_set_error(GP_ERR_CORRUPT, "malformed signature: missing <email>");
    }

    name_len = (size_t)(lt - line);
    while (name_len > 0 && line[name_len - 1] == ' ') {
        name_len--;
    }
    email_len = (size_t)(gt - lt - 1);

    out->name = gp_strndup_local(line, name_len);
    out->email = gp_strndup_local(lt + 1, email_len);
    if (!out->name || !out->email) {
        gp_signature_free(out);
        return gp_set_error(GP_ERR_NOMEM, "out of memory parsing signature");
    }

    /* Parse timestamp and timezone after '>' */
    ts_start = gt + 1;
    while (ts_start < line + len && *ts_start == ' ') {
        ts_start++;
    }
    if (ts_start >= line + len) {
        gp_signature_free(out);
        return gp_set_error(GP_ERR_CORRUPT, "malformed signature: missing timestamp");
    }

    {
        char tmp[64];
        size_t rem = (size_t)((line + len) - ts_start);
        if (rem >= sizeof(tmp)) rem = sizeof(tmp) - 1;
        memcpy(tmp, ts_start, rem);
        tmp[rem] = '\0';

        ts_val = strtoll(tmp, &endptr, 10);
        if (!endptr || endptr == tmp) {
            gp_signature_free(out);
            return gp_set_error(GP_ERR_CORRUPT, "malformed signature: invalid timestamp");
        }
        out->time = (int64_t)ts_val;

        while (*endptr == ' ') endptr++;
        if (*endptr == '+' || *endptr == '-') {
            tz_sign = (*endptr == '-') ? -1 : 1;
            endptr++;
            if (strlen(endptr) >= 4 &&
                endptr[0] >= '0' && endptr[0] <= '9' &&
                endptr[1] >= '0' && endptr[1] <= '9' &&
                endptr[2] >= '0' && endptr[2] <= '9' &&
                endptr[3] >= '0' && endptr[3] <= '9') {
                tz_hh = (endptr[0] - '0') * 10 + (endptr[1] - '0');
                tz_mm = (endptr[2] - '0') * 10 + (endptr[3] - '0');
                out->tz_offset_minutes = tz_sign * (tz_hh * 60 + tz_mm);
            }
        }
    }

    return GP_OK;
}

static gp_error_t gp_format_signature(gp_buf *buf, const gp_signature *sig) {
    int32_t offset = sig->tz_offset_minutes;
    char sign = '+';
    int hh, mm;

    if (!sig->name || !sig->email) {
        return gp_set_error(GP_ERR_INVALID_ARG, "signature name and email are required");
    }
    if (offset < 0) {
        sign = '-';
        offset = -offset;
    }
    hh = (int)(offset / 60);
    mm = (int)(offset % 60);

    return gp_buf_printf(buf, "%s <%s> %lld %c%02d%02d",
                         sig->name, sig->email, (long long)sig->time, sign, hh, mm);
}

/* ============================================================================
 * Tree Objects
 * ============================================================================ */

GP_API gp_error_t gp_tree_parse(const void *data, size_t size, gp_tree *out) {
    const uint8_t *p = (const uint8_t *)data;
    const uint8_t *end = p + size;
    gp_tree_entry *entries = NULL;
    size_t count = 0;
    size_t cap = 0;

    if (!out || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tree_parse arguments");
    }
    memset(out, 0, sizeof(*out));

    while (p < end) {
        uint32_t mode = 0;
        const uint8_t *name_start;
        const uint8_t *nul;
        size_t name_len;
        char *name_copy;

        /* Parse octal mode until space */
        if (*p < '0' || *p > '7') {
            goto corrupt;
        }
        while (p < end && *p != ' ') {
            if (*p < '0' || *p > '7') goto corrupt;
            mode = (mode << 3) | (uint32_t)(*p - '0');
            p++;
        }
        if (p >= end || *p != ' ') goto corrupt;
        p++; /* skip ' ' */

        name_start = p;
        nul = (const uint8_t *)memchr(name_start, '\0', (size_t)(end - name_start));
        if (!nul) goto corrupt;
        name_len = (size_t)(nul - name_start);
        if (name_len == 0) goto corrupt;

        p = nul + 1;
        if ((size_t)(end - p) < GP_OID_RAW_SIZE) goto corrupt;

        if (count == cap) {
            size_t new_cap = cap ? cap * 2 : 16;
            gp_tree_entry *tmp = (gp_tree_entry *)realloc(entries, new_cap * sizeof(gp_tree_entry));
            if (!tmp) {
                out->entries = entries;
                out->count = count;
                gp_tree_free(out);
                return gp_set_error(GP_ERR_NOMEM, "out of memory parsing tree");
            }
            entries = tmp;
            cap = new_cap;
        }

        name_copy = gp_strndup_local((const char *)name_start, name_len);
        if (!name_copy) {
            out->entries = entries;
            out->count = count;
            gp_tree_free(out);
            return gp_set_error(GP_ERR_NOMEM, "out of memory copying tree entry name");
        }

        entries[count].mode = mode;
        entries[count].name = name_copy;
        memcpy(entries[count].oid.raw, p, GP_OID_RAW_SIZE);
        count++;
        p += GP_OID_RAW_SIZE;
    }

    out->entries = entries;
    out->count = count;
    return GP_OK;

corrupt:
    out->entries = entries;
    out->count = count;
    gp_tree_free(out);
    return gp_set_error(GP_ERR_CORRUPT, "corrupt tree object");
}

/* Git's canonical tree entry comparator: directories compare with virtual trailing '/' */
static int gp_tree_entry_cmp(const void *va, const void *vb) {
    const gp_tree_entry *a = (const gp_tree_entry *)va;
    const gp_tree_entry *b = (const gp_tree_entry *)vb;
    size_t la = strlen(a->name);
    size_t lb = strlen(b->name);
    size_t min_len = la < lb ? la : lb;
    int cmp = memcmp(a->name, b->name, min_len);
    unsigned char ca, cb;

    if (cmp != 0) return cmp;
    ca = (la > min_len) ? (unsigned char)a->name[min_len]
                        : ((a->mode == GP_MODE_TREE) ? (unsigned char)'/' : 0);
    cb = (lb > min_len) ? (unsigned char)b->name[min_len]
                        : ((b->mode == GP_MODE_TREE) ? (unsigned char)'/' : 0);
    if (ca < cb) return -1;
    if (ca > cb) return 1;
    return 0;
}

GP_API gp_error_t gp_tree_serialize(const gp_tree *tree, uint8_t **out_data, size_t *out_size) {
    gp_tree_entry *sorted = NULL;
    gp_buf buf = GP_BUF_INIT;
    size_t i;
    gp_error_t err;

    if (!tree || !out_data || !out_size) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tree_serialize arguments");
    }

    if (tree->count > 0) {
        sorted = (gp_tree_entry *)malloc(tree->count * sizeof(gp_tree_entry));
        if (!sorted) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory sorting tree");
        }
        memcpy(sorted, tree->entries, tree->count * sizeof(gp_tree_entry));
        qsort(sorted, tree->count, sizeof(gp_tree_entry), gp_tree_entry_cmp);
    }

    for (i = 0; i < tree->count; i++) {
        if (!sorted[i].name || sorted[i].name[0] == '\0') {
            free(sorted);
            gp_buf_free(&buf);
            return gp_set_error(GP_ERR_INVALID_ARG, "tree entry has empty name");
        }
        err = gp_buf_printf(&buf, "%o %s", (unsigned)sorted[i].mode, sorted[i].name);
        if (err != GP_OK) goto fail;
        err = gp_buf_putc(&buf, '\0');
        if (err != GP_OK) goto fail;
        err = gp_buf_put(&buf, sorted[i].oid.raw, GP_OID_RAW_SIZE);
        if (err != GP_OK) goto fail;
    }

    free(sorted);
    *out_data = (uint8_t *)gp_buf_detach(&buf, out_size);
    if (!*out_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing tree");
    }
    return GP_OK;

fail:
    free(sorted);
    gp_buf_free(&buf);
    return err;
}

GP_API const gp_tree_entry *gp_tree_find(const gp_tree *tree, const char *name) {
    size_t i;
    if (!tree || !name) return NULL;
    for (i = 0; i < tree->count; i++) {
        if (strcmp(tree->entries[i].name, name) == 0) {
            return &tree->entries[i];
        }
    }
    return NULL;
}

GP_API void gp_tree_free(gp_tree *tree) {
    size_t i;
    if (!tree) return;
    for (i = 0; i < tree->count; i++) {
        free(tree->entries[i].name);
    }
    free(tree->entries);
    tree->entries = NULL;
    tree->count = 0;
}

/* ============================================================================
 * Commit Objects
 * ============================================================================ */

GP_API gp_error_t gp_commit_parse(const void *data, size_t size, gp_commit_obj *out) {
    const char *p = (const char *)data;
    const char *end = p + size;
    bool has_tree = false, has_author = false, has_committer = false;
    size_t parent_cap = 0;
    gp_error_t err;

    if (!out || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid commit_parse arguments");
    }
    memset(out, 0, sizeof(*out));

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        size_t line_len = nl ? (size_t)(nl - p) : (size_t)(end - p);

        /* Blank line separates headers from commit message */
        if (line_len == 0) {
            p = nl ? nl + 1 : end;
            break;
        }

        if (line_len == 45 && memcmp(p, "tree ", 5) == 0) {
            char hex[41];
            memcpy(hex, p + 5, 40);
            hex[40] = '\0';
            err = gp_oid_from_hex(&out->tree, hex);
            if (err != GP_OK) goto fail;
            has_tree = true;
        } else if (line_len == 47 && memcmp(p, "parent ", 7) == 0) {
            char hex[41];
            gp_oid parent_oid;
            memcpy(hex, p + 7, 40);
            hex[40] = '\0';
            err = gp_oid_from_hex(&parent_oid, hex);
            if (err != GP_OK) goto fail;

            if (out->parent_count == parent_cap) {
                size_t new_cap = parent_cap ? parent_cap * 2 : 4;
                gp_oid *tmp = (gp_oid *)realloc(out->parents, new_cap * sizeof(gp_oid));
                if (!tmp) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing commit parents");
                    goto fail;
                }
                out->parents = tmp;
                parent_cap = new_cap;
            }
            out->parents[out->parent_count++] = parent_oid;
        } else if (line_len > 7 && memcmp(p, "author ", 7) == 0) {
            gp_signature_free(&out->author);
            err = gp_parse_signature(p + 7, line_len - 7, &out->author);
            if (err != GP_OK) goto fail;
            has_author = true;
        } else if (line_len > 10 && memcmp(p, "committer ", 10) == 0) {
            gp_signature_free(&out->committer);
            err = gp_parse_signature(p + 10, line_len - 10, &out->committer);
            if (err != GP_OK) goto fail;
            has_committer = true;
        }
        /* Other headers (e.g., gpgsig, encoding) are safely ignored */

        p = nl ? nl + 1 : end;
    }

    if (!has_tree || !has_author || !has_committer) {
        err = gp_set_error(GP_ERR_CORRUPT, "commit missing required header(s)");
        goto fail;
    }

    out->message = gp_strndup_local(p, (size_t)(end - p));
    if (!out->message) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory copying commit message");
        goto fail;
    }
    return GP_OK;

fail:
    gp_commit_free(out);
    return err;
}

GP_API gp_error_t gp_commit_serialize(const gp_commit_obj *commit, uint8_t **out_data, size_t *out_size) {
    gp_buf buf = GP_BUF_INIT;
    char hex[GP_OID_HEX_SIZE];
    size_t i;
    gp_error_t err;

    if (!commit || !out_data || !out_size) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid commit_serialize arguments");
    }

    gp_oid_to_hex(&commit->tree, hex);
    err = gp_buf_printf(&buf, "tree %s\n", hex);
    if (err != GP_OK) goto fail;

    for (i = 0; i < commit->parent_count; i++) {
        gp_oid_to_hex(&commit->parents[i], hex);
        err = gp_buf_printf(&buf, "parent %s\n", hex);
        if (err != GP_OK) goto fail;
    }

    err = gp_buf_puts(&buf, "author ");
    if (err != GP_OK) goto fail;
    err = gp_format_signature(&buf, &commit->author);
    if (err != GP_OK) goto fail;
    err = gp_buf_putc(&buf, '\n');
    if (err != GP_OK) goto fail;

    err = gp_buf_puts(&buf, "committer ");
    if (err != GP_OK) goto fail;
    err = gp_format_signature(&buf, &commit->committer);
    if (err != GP_OK) goto fail;
    err = gp_buf_puts(&buf, "\n\n");
    if (err != GP_OK) goto fail;

    if (commit->message) {
        err = gp_buf_puts(&buf, commit->message);
        if (err != GP_OK) goto fail;
    }

    *out_data = (uint8_t *)gp_buf_detach(&buf, out_size);
    if (!*out_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing commit");
    }
    return GP_OK;

fail:
    gp_buf_free(&buf);
    return err;
}

GP_API void gp_commit_free(gp_commit_obj *commit) {
    if (!commit) return;
    free(commit->parents);
    commit->parents = NULL;
    commit->parent_count = 0;
    gp_signature_free(&commit->author);
    gp_signature_free(&commit->committer);
    free(commit->message);
    commit->message = NULL;
}

/* ============================================================================
 * Annotated Tag Objects
 * ============================================================================ */

GP_API gp_error_t gp_tag_parse(const void *data, size_t size, gp_tag_obj *out) {
    const char *p = (const char *)data;
    const char *end = p + size;
    bool has_object = false, has_type = false, has_tag = false;
    gp_error_t err;

    if (!out || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tag_parse arguments");
    }
    memset(out, 0, sizeof(*out));

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        size_t line_len = nl ? (size_t)(nl - p) : (size_t)(end - p);

        if (line_len == 0) {
            p = nl ? nl + 1 : end;
            break;
        }

        if (line_len == 47 && memcmp(p, "object ", 7) == 0) {
            char hex[41];
            memcpy(hex, p + 7, 40);
            hex[40] = '\0';
            err = gp_oid_from_hex(&out->target, hex);
            if (err != GP_OK) goto fail;
            has_object = true;
        } else if (line_len > 5 && memcmp(p, "type ", 5) == 0) {
            char tname[16];
            size_t tlen = line_len - 5;
            if (tlen >= sizeof(tname)) {
                err = gp_set_error(GP_ERR_CORRUPT, "invalid tag target type");
                goto fail;
            }
            memcpy(tname, p + 5, tlen);
            tname[tlen] = '\0';
            out->target_type = gp_object_type_from_name(tname);
            if (out->target_type == GP_OBJ_INVALID) {
                err = gp_set_error(GP_ERR_CORRUPT, "unknown tag target type '%s'", tname);
                goto fail;
            }
            has_type = true;
        } else if (line_len > 4 && memcmp(p, "tag ", 4) == 0) {
            free(out->name);
            out->name = gp_strndup_local(p + 4, line_len - 4);
            if (!out->name) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory copying tag name");
                goto fail;
            }
            has_tag = true;
        } else if (line_len > 7 && memcmp(p, "tagger ", 7) == 0) {
            gp_signature_free(&out->tagger);
            err = gp_parse_signature(p + 7, line_len - 7, &out->tagger);
            if (err != GP_OK) goto fail;
            out->has_tagger = true;
        }

        p = nl ? nl + 1 : end;
    }

    if (!has_object || !has_type || !has_tag) {
        err = gp_set_error(GP_ERR_CORRUPT, "tag missing required header(s)");
        goto fail;
    }

    out->message = gp_strndup_local(p, (size_t)(end - p));
    if (!out->message) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory copying tag message");
        goto fail;
    }
    return GP_OK;

fail:
    gp_tag_free(out);
    return err;
}

GP_API gp_error_t gp_tag_serialize(const gp_tag_obj *tag, uint8_t **out_data, size_t *out_size) {
    gp_buf buf = GP_BUF_INIT;
    char hex[GP_OID_HEX_SIZE];
    gp_error_t err;

    if (!tag || !tag->name || tag->target_type == GP_OBJ_INVALID || !out_data || !out_size) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid tag_serialize arguments");
    }

    gp_oid_to_hex(&tag->target, hex);
    err = gp_buf_printf(&buf, "object %s\ntype %s\ntag %s\n",
                        hex, gp_object_type_name(tag->target_type), tag->name);
    if (err != GP_OK) goto fail;

    if (tag->has_tagger) {
        err = gp_buf_puts(&buf, "tagger ");
        if (err != GP_OK) goto fail;
        err = gp_format_signature(&buf, &tag->tagger);
        if (err != GP_OK) goto fail;
        err = gp_buf_putc(&buf, '\n');
        if (err != GP_OK) goto fail;
    }

    err = gp_buf_putc(&buf, '\n');
    if (err != GP_OK) goto fail;
    if (tag->message) {
        err = gp_buf_puts(&buf, tag->message);
        if (err != GP_OK) goto fail;
    }

    *out_data = (uint8_t *)gp_buf_detach(&buf, out_size);
    if (!*out_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory finalizing tag");
    }
    return GP_OK;

fail:
    gp_buf_free(&buf);
    return err;
}

GP_API void gp_tag_free(gp_tag_obj *tag) {
    if (!tag) return;
    free(tag->name);
    tag->name = NULL;
    gp_signature_free(&tag->tagger);
    tag->has_tagger = false;
    free(tag->message);
    tag->message = NULL;
}
