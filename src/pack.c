#include "internal/pack.h"
#include "internal/buf.h"
#include "internal/platform.h"
#include "internal/zlib.h"

#include <stdlib.h>
#include <string.h>

#define GP_PACK_OBJ_OFS_DELTA 6
#define GP_PACK_OBJ_REF_DELTA 7
#define GP_PACK_MAX_DELTA_DEPTH 64

static uint32_t gp_read_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] <<  8) |
           ((uint32_t)p[3]);
}

static uint64_t gp_read_be64(const uint8_t *p) {
    return ((uint64_t)gp_read_be32(p) << 32) | (uint64_t)gp_read_be32(p + 4);
}

/* Look up `oid` in a pack index v2 buffer. Returns true + *out_offset if found. */
static bool gp_idx_v2_find(const uint8_t *idx, size_t idx_len, const gp_oid *oid, uint64_t *out_offset) {
    uint32_t total;
    uint32_t lo, hi;
    size_t oid_table_off;
    size_t off32_table_off;
    size_t off64_table_off;

    /* Header (8) + fanout (256*4 = 1024) + trailers (40) */
    if (idx_len < 8 + 1024 + 40) return false;
    if (idx[0] != 0xFFu || idx[1] != 't' || idx[2] != 'O' || idx[3] != 'c') return false;
    if (gp_read_be32(idx + 4) != 2u) return false;

    total = gp_read_be32(idx + 8 + 255 * 4);
    oid_table_off = 8 + 256 * 4;
    off32_table_off = oid_table_off + (size_t)total * 20 + (size_t)total * 4;
    off64_table_off = off32_table_off + (size_t)total * 4;

    if (off64_table_off + 40 > idx_len) return false;

    lo = (oid->raw[0] == 0) ? 0u : gp_read_be32(idx + 8 + ((size_t)oid->raw[0] - 1) * 4);
    hi = gp_read_be32(idx + 8 + (size_t)oid->raw[0] * 4);
    if (lo > hi || hi > total) return false;

    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        const uint8_t *cand = idx + oid_table_off + (size_t)mid * 20;
        int cmp = memcmp(oid->raw, cand, 20);
        if (cmp == 0) {
            uint32_t off32 = gp_read_be32(idx + off32_table_off + (size_t)mid * 4);
            if (off32 & 0x80000000u) {
                uint32_t idx64 = off32 & 0x7FFFFFFFu;
                size_t pos64 = off64_table_off + (size_t)idx64 * 8;
                if (pos64 + 8 > idx_len) return false;
                *out_offset = gp_read_be64(idx + pos64);
            } else {
                *out_offset = (uint64_t)off32;
            }
            return true;
        }
        if (cmp < 0) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return false;
}

static bool gp_read_delta_varint(const uint8_t **p, const uint8_t *end, size_t *out) {
    size_t val = 0;
    unsigned int shift = 0;
    while (*p < end) {
        uint8_t b = *(*p)++;
        val |= ((size_t)(b & 0x7Fu)) << shift;
        if ((b & 0x80u) == 0) {
            *out = val;
            return true;
        }
        shift += 7;
        if (shift >= sizeof(size_t) * 8) return false;
    }
    return false;
}

static gp_error_t gp_apply_delta(
    const uint8_t *base,
    size_t         base_len,
    const uint8_t *delta,
    size_t         delta_len,
    uint8_t      **out_data,
    size_t        *out_len
) {
    const uint8_t *p = delta;
    const uint8_t *end = delta + delta_len;
    size_t src_size = 0, dst_size = 0;
    uint8_t *dst = NULL;
    size_t dst_pos = 0;

    if (!gp_read_delta_varint(&p, end, &src_size) ||
        !gp_read_delta_varint(&p, end, &dst_size)) {
        return gp_set_error(GP_ERR_CORRUPT, "truncated delta header");
    }

    if (src_size != base_len) {
        return gp_set_error(GP_ERR_CORRUPT, "delta base size mismatch (%zu != %zu)", src_size, base_len);
    }

    dst = (uint8_t *)malloc(dst_size + 1);
    if (!dst) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory allocating delta result (%zu bytes)", dst_size);
    }

    while (p < end) {
        uint8_t cmd = *p++;
        if (cmd & 0x80u) {
            /* Copy from base */
            size_t cp_off = 0;
            size_t cp_size = 0;
            if (cmd & 0x01u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++); }
            if (cmd & 0x02u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++) << 8; }
            if (cmd & 0x04u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++) << 16; }
            if (cmd & 0x08u) { if (p >= end) goto corrupt; cp_off  |= ((size_t)*p++) << 24; }
            if (cmd & 0x10u) { if (p >= end) goto corrupt; cp_size |= ((size_t)*p++); }
            if (cmd & 0x20u) { if (p >= end) goto corrupt; cp_size |= ((size_t)*p++) << 8; }
            if (cmd & 0x40u) { if (p >= end) goto corrupt; cp_size |= ((size_t)*p++) << 16; }
            if (cp_size == 0) cp_size = 0x10000u;

            if (cp_off > base_len || cp_size > base_len - cp_off || cp_size > dst_size - dst_pos) {
                goto corrupt;
            }
            memcpy(dst + dst_pos, base + cp_off, cp_size);
            dst_pos += cp_size;
        } else if (cmd > 0) {
            /* Insert literal bytes */
            if ((size_t)(end - p) < cmd || cmd > dst_size - dst_pos) {
                goto corrupt;
            }
            memcpy(dst + dst_pos, p, cmd);
            p += cmd;
            dst_pos += cmd;
        } else {
            goto corrupt;
        }
    }

    if (dst_pos != dst_size) {
        goto corrupt;
    }

    dst[dst_size] = '\0';
    *out_data = dst;
    *out_len = dst_size;
    return GP_OK;

corrupt:
    free(dst);
    return gp_set_error(GP_ERR_CORRUPT, "corrupt packfile delta stream");
}

static gp_error_t gp_pack_decode_at(
    const char    *objects_dir,
    const uint8_t *pack,
    size_t         pack_len,
    uint64_t       offset,
    int            depth,
    gp_raw_object *out
) {
    const uint8_t *p;
    const uint8_t *end;
    uint8_t b;
    unsigned int obj_type;
    uint64_t obj_size;
    unsigned int shift;
    gp_buf inflated = GP_BUF_INIT;
    gp_error_t err;

    if (depth > GP_PACK_MAX_DELTA_DEPTH) {
        return gp_set_error(GP_ERR_CORRUPT, "packfile delta chain too deep");
    }
    if (offset >= pack_len || pack_len < 12) {
        return gp_set_error(GP_ERR_CORRUPT, "packfile offset out of bounds");
    }
    if (memcmp(pack, "PACK", 4) != 0 || gp_read_be32(pack + 4) != 2u) {
        return gp_set_error(GP_ERR_CORRUPT, "invalid packfile header");
    }

    p = pack + (size_t)offset;
    end = pack + pack_len;

    b = *p++;
    obj_type = (b >> 4) & 0x07u;
    obj_size = (uint64_t)(b & 0x0Fu);
    shift = 4;
    while (b & 0x80u) {
        if (p >= end) return gp_set_error(GP_ERR_CORRUPT, "truncated pack entry header");
        b = *p++;
        obj_size |= ((uint64_t)(b & 0x7Fu)) << shift;
        shift += 7;
    }

    if (obj_type >= GP_OBJ_COMMIT && obj_type <= GP_OBJ_TAG) {
        uint8_t *payload;
        err = gp_zlib_inflate(p, (size_t)(end - p), &inflated, NULL);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }
        if (inflated.len != (size_t)obj_size) {
            gp_buf_free(&inflated);
            return gp_set_error(GP_ERR_CORRUPT, "pack entry inflated size mismatch");
        }
        payload = (uint8_t *)gp_buf_detach(&inflated, &out->size);
        if (!payload) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory detaching pack payload");
        }
        out->type = (gp_object_type_t)obj_type;
        out->data = payload;
        return GP_OK;
    }

    if (obj_type == GP_PACK_OBJ_OFS_DELTA) {
        uint64_t neg_off;
        gp_raw_object base_obj;
        uint8_t *resolved = NULL;
        size_t resolved_len = 0;

        if (p >= end) return gp_set_error(GP_ERR_CORRUPT, "truncated OFS_DELTA offset");
        b = *p++;
        neg_off = (uint64_t)(b & 0x7Fu);
        while (b & 0x80u) {
            if (p >= end) return gp_set_error(GP_ERR_CORRUPT, "truncated OFS_DELTA varint");
            b = *p++;
            neg_off = ((neg_off + 1u) << 7) | (uint64_t)(b & 0x7Fu);
        }
        if (neg_off == 0 || neg_off > offset) {
            return gp_set_error(GP_ERR_CORRUPT, "invalid OFS_DELTA negative offset");
        }

        err = gp_zlib_inflate(p, (size_t)(end - p), &inflated, NULL);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        memset(&base_obj, 0, sizeof(base_obj));
        err = gp_pack_decode_at(objects_dir, pack, pack_len, offset - neg_off, depth + 1, &base_obj);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        err = gp_apply_delta(base_obj.data, base_obj.size,
                             (const uint8_t *)inflated.data, inflated.len,
                             &resolved, &resolved_len);
        gp_buf_free(&inflated);
        if (err != GP_OK) {
            gp_raw_object_free(&base_obj);
            return err;
        }

        out->type = base_obj.type;
        out->data = resolved;
        out->size = resolved_len;
        gp_raw_object_free(&base_obj);
        return GP_OK;
    }

    if (obj_type == GP_PACK_OBJ_REF_DELTA) {
        gp_oid base_oid;
        gp_raw_object base_obj;
        uint8_t *resolved = NULL;
        size_t resolved_len = 0;

        if ((size_t)(end - p) < GP_OID_RAW_SIZE) {
            return gp_set_error(GP_ERR_CORRUPT, "truncated REF_DELTA base OID");
        }
        memcpy(base_oid.raw, p, GP_OID_RAW_SIZE);
        p += GP_OID_RAW_SIZE;

        err = gp_zlib_inflate(p, (size_t)(end - p), &inflated, NULL);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        memset(&base_obj, 0, sizeof(base_obj));
        err = gp_odb_read(objects_dir, &base_oid, &base_obj);
        if (err != GP_OK) {
            gp_buf_free(&inflated);
            return err;
        }

        err = gp_apply_delta(base_obj.data, base_obj.size,
                             (const uint8_t *)inflated.data, inflated.len,
                             &resolved, &resolved_len);
        gp_buf_free(&inflated);
        if (err != GP_OK) {
            gp_raw_object_free(&base_obj);
            return err;
        }

        out->type = base_obj.type;
        out->data = resolved;
        out->size = resolved_len;
        gp_raw_object_free(&base_obj);
        return GP_OK;
    }

    return gp_set_error(GP_ERR_CORRUPT, "unknown packfile object type %u", obj_type);
}

typedef struct gp_pack_search_ctx {
    const char    *objects_dir;
    const char    *pack_dir;
    const gp_oid  *oid;
    gp_raw_object *out; /* NULL for exists-only check */
    bool           found;
    gp_error_t     err;
} gp_pack_search_ctx;

static gp_error_t gp_pack_scan_cb(const char *name, bool is_dir, void *payload) {
    gp_pack_search_ctx *ctx = (gp_pack_search_ctx *)payload;
    size_t nlen = strlen(name);
    gp_buf idx_path = GP_BUF_INIT;
    gp_buf idx_buf = GP_BUF_INIT;
    gp_buf pack_path = GP_BUF_INIT;
    gp_buf pack_buf = GP_BUF_INIT;
    uint64_t offset = 0;
    gp_error_t err;

    if (ctx->found || is_dir) return GP_OK;
    if (nlen <= 4 || strcmp(name + nlen - 4, ".idx") != 0) return GP_OK;

    err = gp_path_join(&idx_path, ctx->pack_dir, name);
    if (err != GP_OK) goto cleanup;

    if (gp_fs_read_file(idx_path.data, &idx_buf) != GP_OK) {
        goto cleanup;
    }

    if (!gp_idx_v2_find((const uint8_t *)idx_buf.data, idx_buf.len, ctx->oid, &offset)) {
        goto cleanup;
    }

    ctx->found = true;
    if (ctx->out) {
        /* Build matching .pack path */
        err = gp_buf_put(&pack_path, idx_path.data, idx_path.len - 4);
        if (err == GP_OK) err = gp_buf_puts(&pack_path, ".pack");
        if (err == GP_OK) err = gp_fs_read_file(pack_path.data, &pack_buf);
        if (err == GP_OK) {
            err = gp_pack_decode_at(ctx->objects_dir,
                                    (const uint8_t *)pack_buf.data, pack_buf.len,
                                    offset, 0, ctx->out);
        }
        ctx->err = err;
    }

cleanup:
    gp_buf_free(&idx_path);
    gp_buf_free(&idx_buf);
    gp_buf_free(&pack_path);
    gp_buf_free(&pack_buf);
    return GP_OK;
}

GP_INTERNAL bool gp_pack_exists(const char *objects_dir, const gp_oid *oid) {
    gp_buf pack_dir = GP_BUF_INIT;
    gp_pack_search_ctx ctx;

    if (!objects_dir || !oid) return false;
    if (gp_path_join(&pack_dir, objects_dir, "pack") != GP_OK) {
        gp_buf_free(&pack_dir);
        return false;
    }
    if (!gp_fs_is_dir(pack_dir.data)) {
        gp_buf_free(&pack_dir);
        return false;
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.objects_dir = objects_dir;
    ctx.pack_dir = pack_dir.data;
    ctx.oid = oid;
    ctx.out = NULL;
    (void)gp_fs_listdir(pack_dir.data, gp_pack_scan_cb, &ctx);

    gp_buf_free(&pack_dir);
    return ctx.found;
}

GP_INTERNAL gp_error_t gp_pack_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
) {
    gp_buf pack_dir = GP_BUF_INIT;
    gp_pack_search_ctx ctx;
    gp_error_t err;

    if (!objects_dir || !oid || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid pack_read arguments");
    }

    err = gp_path_join(&pack_dir, objects_dir, "pack");
    if (err != GP_OK) {
        gp_buf_free(&pack_dir);
        return err;
    }
    if (!gp_fs_is_dir(pack_dir.data)) {
        gp_buf_free(&pack_dir);
        return GP_ERR_NOT_FOUND;
    }

    memset(&ctx, 0, sizeof(ctx));
    ctx.objects_dir = objects_dir;
    ctx.pack_dir = pack_dir.data;
    ctx.oid = oid;
    ctx.out = out;
    ctx.err = GP_OK;

    (void)gp_fs_listdir(pack_dir.data, gp_pack_scan_cb, &ctx);
    gp_buf_free(&pack_dir);

    if (!ctx.found) {
        return GP_ERR_NOT_FOUND;
    }
    return ctx.err;
}
