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

/* ============================================================================
 * Structured Git Objects: Signature, Tree, Commit, Tag
 * ============================================================================ */

/* Standard Git file modes */
#define GP_MODE_TREE    0040000u
#define GP_MODE_BLOB    0100644u
#define GP_MODE_EXEC    0100755u
#define GP_MODE_SYMLINK 0120000u
#define GP_MODE_GITLINK 0160000u

typedef struct gp_signature {
    char   *name;
    char   *email;
    int64_t time;              /* Unix timestamp (seconds since epoch, UTC) */
    int32_t tz_offset_minutes; /* Timezone offset in minutes (e.g. -360 for -0600) */
} gp_signature;

typedef struct gp_tree_entry {
    uint32_t mode;
    char    *name;
    gp_oid   oid;
} gp_tree_entry;

typedef struct gp_tree {
    gp_tree_entry *entries;
    size_t         count;
} gp_tree;

typedef struct gp_commit_obj {
    gp_oid       tree;
    gp_oid      *parents;
    size_t       parent_count;
    gp_signature author;
    gp_signature committer;
    char        *message;
} gp_commit_obj;

typedef struct gp_tag_obj {
    gp_oid           target;
    gp_object_type_t target_type;
    char            *name;
    gp_signature     tagger;
    bool             has_tagger;
    char            *message;
} gp_tag_obj;

/* Tree API */
GP_API gp_error_t gp_tree_parse(const void *data, size_t size, gp_tree *out);
GP_API gp_error_t gp_tree_serialize(const gp_tree *tree, uint8_t **out_data, size_t *out_size);
GP_API const gp_tree_entry *gp_tree_find(const gp_tree *tree, const char *name);
GP_API void gp_tree_free(gp_tree *tree);

/* Commit API */
GP_API gp_error_t gp_commit_parse(const void *data, size_t size, gp_commit_obj *out);
GP_API gp_error_t gp_commit_serialize(const gp_commit_obj *commit, uint8_t **out_data, size_t *out_size);
GP_API void gp_commit_free(gp_commit_obj *commit);

/* Tag API */
GP_API gp_error_t gp_tag_parse(const void *data, size_t size, gp_tag_obj *out);
GP_API gp_error_t gp_tag_serialize(const gp_tag_obj *tag, uint8_t **out_data, size_t *out_size);
GP_API void gp_tag_free(gp_tag_obj *tag);

/* Signature helper */
GP_API void gp_signature_free(gp_signature *sig);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OBJECT_H */
