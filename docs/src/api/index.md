# Index & Staging Area (`index.h`)

Header: `include/gitport/index.h`

Reads and writes Git's binary staging area (`.git/index`, `DIRC` versions 2 and 3), manages conflict stages `0`–`3`, and converts between flat index entries and nested Git tree objects.

---

## Types & Macros

```c
typedef struct gp_index_entry {
    uint32_t ctime_sec;
    uint32_t ctime_nsec;
    uint32_t mtime_sec;
    uint32_t mtime_nsec;
    uint32_t dev;
    uint32_t ino;
    uint32_t mode;
    uint32_t uid;
    uint32_t gid;
    uint32_t file_size;
    gp_oid   oid;
    uint16_t flags; /* stage = (flags >> 12) & 3 */
    char    *path;
} gp_index_entry;

typedef struct gp_index {
    gp_index_entry *entries;
    size_t          count;
    size_t          cap;
} gp_index;

#define GP_INDEX_STAGE(entry) (((entry)->flags >> 12) & 3u)
```

---

## Functions

```c
GP_API void                  gp_index_init(gp_index *idx);
GP_API void                  gp_index_free(gp_index *idx);
GP_API gp_error_t            gp_index_read(const gp_repo *repo, gp_index *idx);
GP_API gp_error_t            gp_index_write(const gp_repo *repo, const gp_index *idx);
GP_API const gp_index_entry *gp_index_find(const gp_index *idx, const char *path, uint8_t stage);
GP_API gp_error_t            gp_index_add_entry(gp_index *idx, const gp_index_entry *entry);
GP_API gp_error_t            gp_index_remove(gp_index *idx, const char *path);
GP_API bool                  gp_index_has_conflicts(const gp_index *idx);
GP_API gp_error_t            gp_index_write_tree(const gp_repo *repo, const gp_index *idx, gp_oid *out_tree_oid);
GP_API gp_error_t            gp_index_read_tree(const gp_repo *repo, const gp_oid *tree_oid, gp_index *idx);
```

### Key Behaviors
- `gp_index_read()` verifies the trailing 20-byte SHA-1 checksum; if `.git/index` does not exist yet (freshly initialized repo), initializes an empty index and returns `GP_OK`.
- `gp_index_add_entry()` maintains Git's canonical `(path, stage)` sort order. Adding a stage-`0` entry automatically resolves/clears any stage `1`/`2`/`3` conflict entries for the same path.
- `gp_index_write_tree()` refuses with `GP_ERR_CONFLICT` if any entry has stage > 0; otherwise recursively writes nested tree objects bottom-up to ODB.
- `gp_index_read_tree()` clears `idx` and recursively flattens a tree OID into stage-`0` index entries.
