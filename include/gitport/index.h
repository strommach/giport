#ifndef GITPORT_INDEX_H
#define GITPORT_INDEX_H

#include "common.h"
#include "object.h"
#include "repo.h"

#ifdef __cplusplus
extern "C" {
#endif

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

GP_API void gp_index_init(gp_index *idx);
GP_API void gp_index_free(gp_index *idx);

/**
 * Read `.git/index` into `idx`. If `.git/index` does not exist yet (new repo),
 * initializes an empty index and returns GP_OK.
 */
GP_API gp_error_t gp_index_read(const gp_repo *repo, gp_index *idx);

/**
 * Atomically write `idx` to `.git/index` via `.git/index.lock` with SHA-1 checksum.
 */
GP_API gp_error_t gp_index_write(const gp_repo *repo, const gp_index *idx);

/**
 * Find an entry matching `path` and `stage` (0..3), or NULL if not found.
 */
GP_API const gp_index_entry *gp_index_find(const gp_index *idx, const char *path, uint8_t stage);

/**
 * Insert or replace an index entry (matched by path + stage), maintaining canonical sort order.
 */
GP_API gp_error_t gp_index_add_entry(gp_index *idx, const gp_index_entry *entry);

/**
 * Remove all stages matching `path` from the index.
 * Returns GP_OK if at least one entry was removed, GP_ERR_NOT_FOUND otherwise.
 */
GP_API gp_error_t gp_index_remove(gp_index *idx, const char *path);

/**
 * Return true if any entry in the index has a merge conflict stage (1, 2, or 3).
 */
GP_API bool gp_index_has_conflicts(const gp_index *idx);

/**
 * Recursively build and write Git tree objects from `idx` into `repo`'s ODB.
 * Fails with GP_ERR_CONFLICT if the index contains unresolved conflicts.
 */
GP_API gp_error_t gp_index_write_tree(const gp_repo *repo, const gp_index *idx, gp_oid *out_tree_oid);

/**
 * Clear `idx` and populate it from a Git tree object in `repo`'s ODB.
 */
GP_API gp_error_t gp_index_read_tree(const gp_repo *repo, const gp_oid *tree_oid, gp_index *idx);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_INDEX_H */
