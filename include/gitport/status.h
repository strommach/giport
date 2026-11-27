#ifndef GITPORT_STATUS_H
#define GITPORT_STATUS_H

#include "common.h"
#include "repo.h"

#ifdef __cplusplus
extern "C" {
#endif

#define GP_STATUS_CURRENT        0u
#define GP_STATUS_INDEX_NEW      (1u << 0)
#define GP_STATUS_INDEX_MODIFIED (1u << 1)
#define GP_STATUS_INDEX_DELETED  (1u << 2)
#define GP_STATUS_WT_NEW         (1u << 3)
#define GP_STATUS_WT_MODIFIED    (1u << 4)
#define GP_STATUS_WT_DELETED     (1u << 5)
#define GP_STATUS_CONFLICTED     (1u << 6)
#define GP_STATUS_IGNORED        (1u << 7)

typedef struct gp_status_entry {
    char    *path;
    uint32_t flags;
} gp_status_entry;

typedef struct gp_status_list {
    gp_status_entry *entries;
    size_t           count;
    size_t           cap;
} gp_status_list;

/**
 * Inspect repository status (HEAD vs Index vs Working Tree).
 * If `include_ignored` is true, ignored untracked files are also reported with GP_STATUS_IGNORED.
 * Free `out_list` with gp_status_list_free().
 */
GP_API gp_error_t gp_status(const gp_repo *repo, bool include_ignored, gp_status_list *out_list);

/**
 * Look up the status bitmask for `path` in `list`, or GP_STATUS_CURRENT (0) if clean.
 */
GP_API uint32_t gp_status_find(const gp_status_list *list, const char *path);

/**
 * Free a gp_status_list.
 */
GP_API void gp_status_list_free(gp_status_list *list);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_STATUS_H */
