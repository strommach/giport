#ifndef GITPORT_OBJECT_H
#define GITPORT_OBJECT_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Git object types (numeric values match Git packfile type IDs).
 */
typedef enum gp_object_type_t {
    GP_OBJ_INVALID = 0,
    GP_OBJ_COMMIT  = 1,
    GP_OBJ_TREE    = 2,
    GP_OBJ_BLOB    = 3,
    GP_OBJ_TAG     = 4
} gp_object_type_t;

/**
 * Raw decompressed Git object payload (without the "<type> <size>\0" header).
 * `data` is heap-allocated and NUL-terminated at `data[size]` for convenience.
 */
typedef struct gp_raw_object {
    gp_object_type_t type;
    uint8_t         *data;
    size_t           size;
} gp_raw_object;

/**
 * Return the canonical Git type string ("commit", "tree", "blob", "tag"),
 * or "invalid" for unknown types.
 */
GP_API const char *gp_object_type_name(gp_object_type_t type);

/**
 * Parse a Git object type name into a gp_object_type_t.
 */
GP_API gp_object_type_t gp_object_type_from_name(const char *name);

/**
 * Compute the Git SHA-1 Object ID for a raw object without writing to disk.
 */
GP_API gp_error_t gp_odb_hash(
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
);

/**
 * Check whether an object exists in the given `.git/objects` directory.
 */
GP_API bool gp_odb_exists(const char *objects_dir, const gp_oid *oid);

/**
 * Write a loose object to `<objects_dir>/xx/yyyy...` atomically.
 * If the object already exists on disk, succeeds without overwriting.
 */
GP_API gp_error_t gp_odb_write(
    const char      *objects_dir,
    gp_object_type_t type,
    const void      *data,
    size_t           size,
    gp_oid          *out_oid
);

/**
 * Read and inflate an object from `<objects_dir>`.
 * Caller must release `out` with gp_raw_object_free().
 */
GP_API gp_error_t gp_odb_read(
    const char    *objects_dir,
    const gp_oid  *oid,
    gp_raw_object *out
);

/**
 * Free resources owned by a gp_raw_object.
 */
GP_API void gp_raw_object_free(gp_raw_object *obj);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OBJECT_H */
