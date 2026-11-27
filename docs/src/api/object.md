# Object Database & Objects (`object.h`)

Header: `include/gitport/object.h`

---

## Object Types & File Modes

```c
typedef enum gp_object_type_t {
    GP_OBJ_INVALID = 0,
    GP_OBJ_COMMIT  = 1,
    GP_OBJ_TREE    = 2,
    GP_OBJ_BLOB    = 3,
    GP_OBJ_TAG     = 4
} gp_object_type_t;

#define GP_MODE_TREE    0040000u
#define GP_MODE_BLOB    0100644u
#define GP_MODE_EXEC    0100755u
#define GP_MODE_SYMLINK 0120000u
#define GP_MODE_GITLINK 0160000u
```

```c
GP_API const char      *gp_object_type_name(gp_object_type_t type);
GP_API gp_object_type_t gp_object_type_from_name(const char *name);
```

---

## Object Database (ODB) API

```c
typedef struct gp_raw_object {
    gp_object_type_t type;
    uint8_t         *data; /* NUL-terminated at data[size] */
    size_t           size;
} gp_raw_object;

GP_API gp_error_t gp_odb_hash(gp_object_type_t type, const void *data, size_t size, gp_oid *out_oid);
GP_API bool       gp_odb_exists(const char *objects_dir, const gp_oid *oid);
GP_API gp_error_t gp_odb_write(const char *objects_dir, gp_object_type_t type, const void *data, size_t size, gp_oid *out_oid);
GP_API gp_error_t gp_odb_read(const char *objects_dir, const gp_oid *oid, gp_raw_object *out);
GP_API void       gp_raw_object_free(gp_raw_object *obj);
```

- `gp_odb_exists()` and `gp_odb_read()` check loose objects (`<objects_dir>/xx/yyyy...`) first, then automatically fall back to `.pack`/`.idx` v2 packfiles (resolving `OFS_DELTA` and `REF_DELTA` chains transparently).
- `gp_odb_write()` hashes the object, compresses it with RFC 1950 zlib, and writes atomically via `.lock` (skipping writes if the content-addressed object already exists).

---

## Signatures (`gp_signature`)

```c
typedef struct gp_signature {
    char   *name;
    char   *email;
    int64_t time;              /* Unix timestamp (UTC seconds) */
    int32_t tz_offset_minutes; /* e.g. -360 for -0600, +120 for +0200 */
} gp_signature;

GP_API void gp_signature_free(gp_signature *sig);
```

---

## Trees (`gp_tree`)

```c
typedef struct gp_tree_entry {
    uint32_t mode;
    char    *name;
    gp_oid   oid;
} gp_tree_entry;

typedef struct gp_tree {
    gp_tree_entry *entries;
    size_t         count;
} gp_tree;

GP_API gp_error_t           gp_tree_parse(const void *data, size_t size, gp_tree *out);
GP_API gp_error_t           gp_tree_serialize(const gp_tree *tree, uint8_t **out_data, size_t *out_size);
GP_API const gp_tree_entry *gp_tree_find(const gp_tree *tree, const char *name);
GP_API void                 gp_tree_free(gp_tree *tree);
```

`gp_tree_serialize()` automatically sorts entries using Git's canonical directory sorting rule (mode `GP_MODE_TREE` compares with a virtual trailing `'/'`).

---

## Commits (`gp_commit_obj`)

```c
typedef struct gp_commit_obj {
    gp_oid       tree;
    gp_oid      *parents;
    size_t       parent_count;
    gp_signature author;
    gp_signature committer;
    char        *message;
} gp_commit_obj;

GP_API gp_error_t gp_commit_parse(const void *data, size_t size, gp_commit_obj *out);
GP_API gp_error_t gp_commit_serialize(const gp_commit_obj *commit, uint8_t **out_data, size_t *out_size);
GP_API void       gp_commit_free(gp_commit_obj *commit);
```

---

## Annotated Tags (`gp_tag_obj`)

```c
typedef struct gp_tag_obj {
    gp_oid           target;
    gp_object_type_t target_type;
    char            *name;
    gp_signature     tagger;
    bool             has_tagger;
    char            *message;
} gp_tag_obj;

GP_API gp_error_t gp_tag_parse(const void *data, size_t size, gp_tag_obj *out);
GP_API gp_error_t gp_tag_serialize(const gp_tag_obj *tag, uint8_t **out_data, size_t *out_size);
GP_API void       gp_tag_free(gp_tag_obj *tag);
```
