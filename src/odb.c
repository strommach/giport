#include "gitport/object.h"
#include "internal/buf.h"
#include "internal/pack.h"
#include "internal/platform.h"
#include "internal/sha1.h"
#include "internal/zlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GP_API const char *gp_object_type_name(gp_object_type_t type) {
    switch (type) {
        case GP_OBJ_COMMIT: return "commit";
        case GP_OBJ_TREE:   return "tree";
        case GP_OBJ_BLOB:   return "blob";
        case GP_OBJ_TAG:    return "tag";
        default:            return "invalid";
    }
}

GP_API gp_object_type_t gp_object_type_from_name(const char *name) {
    if (!name) return GP_OBJ_INVALID;
    if (strcmp(name, "commit") == 0) return GP_OBJ_COMMIT;
    if (strcmp(name, "tree") == 0)   return GP_OBJ_TREE;
    if (strcmp(name, "blob") == 0)   return GP_OBJ_BLOB;
    if (strcmp(name, "tag") == 0)    return GP_OBJ_TAG;
    return GP_OBJ_INVALID;
}

static gp_error_t gp_odb_loose_path(gp_buf *out, const char *objects_dir, const gp_oid *oid) {
    char hex[GP_OID_HEX_SIZE];
    char sub[3];
    gp_buf dir = GP_BUF_INIT;
    gp_error_t err;

    gp_oid_to_hex(oid, hex);
    sub[0] = hex[0];
    sub[1] = hex[1];
    sub[2] = '\0';

    err = gp_path_join(&dir, objects_dir, sub);
    if (err != GP_OK) {
        gp_buf_free(&dir);
        return err;
    }
    err = gp_path_join(out, dir.data, hex + 2);
    gp_buf_free(&dir);
    return err;
}

GP_API gp_error_t gp_odb_hash(
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
) {
    const char *type_name;
    char hdr[64];
    int hdr_len;
    gp_sha1_ctx ctx;

    if (!out_oid || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid odb_hash arguments");
    }
    type_name = gp_object_type_name(type);
    if (type == GP_OBJ_INVALID) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid object type");
    }

    hdr_len = snprintf(hdr, sizeof(hdr), "%s %lu", type_name, (unsigned long)size);
    if (hdr_len < 0 || (size_t)hdr_len >= sizeof(hdr)) {
        return gp_set_error(GP_ERR_GENERIC, "failed to format object header");
    }

    gp_sha1_init(&ctx);
    gp_sha1_update(&ctx, hdr, (size_t)hdr_len + 1); /* includes trailing NUL */
    if (size > 0) {
        gp_sha1_update(&ctx, data, size);
    }
    gp_sha1_final(&ctx, out_oid->raw);
    return GP_OK;
}

GP_API bool gp_odb_exists(const char *objects_dir, const gp_oid *oid) {
    gp_buf path = GP_BUF_INIT;
    bool exists = false;

    if (!objects_dir || !oid) return false;
    if (gp_odb_loose_path(&path, objects_dir, oid) == GP_OK) {
        exists = gp_fs_is_file(path.data);
    }
    gp_buf_free(&path);
    if (!exists) {
        exists = gp_pack_exists(objects_dir, oid);
    }
    return exists;
}

GP_API gp_error_t gp_odb_write(
    const char      *objects_dir,
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
) {
    gp_oid oid;
    gp_buf path = GP_BUF_INIT;
    gp_buf raw = GP_BUF_INIT;
    gp_buf compressed = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    const char *type_name;
    gp_error_t err;

    if (!objects_dir || (size > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid odb_write arguments");
    }

    err = gp_odb_hash(type, data, size, &oid);
    if (err != GP_OK) return err;

    if (out_oid) *out_oid = oid;

    err = gp_odb_loose_path(&path, objects_dir, &oid);
    if (err != GP_OK) goto cleanup;

    /* Content-addressed: if object already exists, no need to rewrite */
    if (gp_fs_is_file(path.data)) {
        err = GP_OK;
        goto cleanup;
    }

    type_name = gp_object_type_name(type);
    err = gp_buf_printf(&raw, "%s %lu", type_name, (unsigned long)size);
    if (err != GP_OK) goto cleanup;
    err = gp_buf_putc(&raw, '\0');
    if (err != GP_OK) goto cleanup;
    if (size > 0) {
        err = gp_buf_put(&raw, data, size);
        if (err != GP_OK) goto cleanup;
    }

    err = gp_zlib_deflate(raw.data, raw.len, &compressed);
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_acquire(&lock, path.data);
    if (err == GP_ERR_LOCKED && gp_fs_is_file(path.data)) {
        err = GP_OK;
        goto cleanup;
    }
    if (err != GP_OK) goto cleanup;

    err = gp_lockfile_write(&lock, compressed.data, compressed.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&raw);
    gp_buf_free(&compressed);
    return err;
}

GP_API gp_error_t gp_odb_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
) {
    gp_buf path = GP_BUF_INIT;
    gp_buf compressed = GP_BUF_INIT;
    gp_buf raw = GP_BUF_INIT;
    const char *nul;
    const char *space;
    char type_str[16];
    size_t type_len, hdr_len, expected_size, payload_len;
    gp_object_type_t type;
    uint8_t *payload = NULL;
    gp_error_t err;

    if (!objects_dir || !oid || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid odb_read arguments");
    }

    memset(out, 0, sizeof(*out));

    err = gp_odb_loose_path(&path, objects_dir, oid);
    if (err != GP_OK) goto cleanup;

    if (!gp_fs_is_file(path.data)) {
        err = gp_pack_read(objects_dir, oid, out);
        if (err == GP_ERR_NOT_FOUND) {
            char hex[GP_OID_HEX_SIZE];
            gp_oid_to_hex(oid, hex);
            err = gp_set_error(GP_ERR_NOT_FOUND, "object not found: %s", hex);
        }
        goto cleanup;
    }

    err = gp_fs_read_file(path.data, &compressed);
    if (err != GP_OK) goto cleanup;

    err = gp_zlib_inflate(compressed.data, compressed.len, &raw, NULL);
    if (err != GP_OK) goto cleanup;

    nul = (const char *)memchr(raw.data, '\0', raw.len);
    if (!nul) {
        err = gp_set_error(GP_ERR_CORRUPT, "object missing header NUL terminator");
        goto cleanup;
    }

    hdr_len = (size_t)(nul - raw.data);
    space = (const char *)memchr(raw.data, ' ', hdr_len);
    if (!space) {
        err = gp_set_error(GP_ERR_CORRUPT, "object header missing space separator");
        goto cleanup;
    }

    type_len = (size_t)(space - raw.data);
    if (type_len == 0 || type_len >= sizeof(type_str)) {
        err = gp_set_error(GP_ERR_CORRUPT, "invalid object type length");
        goto cleanup;
    }
    memcpy(type_str, raw.data, type_len);
    type_str[type_len] = '\0';

    type = gp_object_type_from_name(type_str);
    if (type == GP_OBJ_INVALID) {
        err = gp_set_error(GP_ERR_CORRUPT, "unknown object type '%s'", type_str);
        goto cleanup;
    }

    {
        char *endptr = NULL;
        unsigned long parsed = strtoul(space + 1, &endptr, 10);
        if (!endptr || endptr != nul) {
            err = gp_set_error(GP_ERR_CORRUPT, "invalid object size in header");
            goto cleanup;
        }
        expected_size = (size_t)parsed;
    }

    payload_len = raw.len - (hdr_len + 1);
    if (payload_len != expected_size) {
        err = gp_set_error(GP_ERR_CORRUPT, "object size mismatch: header=%zu actual=%zu",
                           expected_size, payload_len);
        goto cleanup;
    }

    payload = (uint8_t *)malloc(payload_len + 1);
    if (!payload) {
        err = gp_set_error(GP_ERR_NOMEM, "out of memory allocating object payload");
        goto cleanup;
    }
    if (payload_len > 0) {
        memcpy(payload, nul + 1, payload_len);
    }
    payload[payload_len] = '\0';

    out->type = type;
    out->data = payload;
    out->size = payload_len;
    err = GP_OK;

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&compressed);
    gp_buf_free(&raw);
    return err;
}

GP_API void gp_raw_object_free(gp_raw_object *obj) {
    if (!obj) return;
    free(obj->data);
    obj->data = NULL;
    obj->size = 0;
    obj->type = GP_OBJ_INVALID;
}
