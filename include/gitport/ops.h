#ifndef GITPORT_OPS_H
#define GITPORT_OPS_H

#include "common.h"
#include "object.h"
#include "repo.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Stage a file or directory (recursively, respecting .gitignore) into the index.
 * Pass "." or "" to stage all changes in the working tree.
 */
GP_API gp_error_t gp_add(const gp_repo *repo, const char *rel_path);

/**
 * Remove a tracked path from the index, and optionally delete it from the working tree.
 */
GP_API gp_error_t gp_remove(const gp_repo *repo, const char *rel_path, bool remove_from_workdir);

/**
 * Create a new commit from the current index state and advance HEAD (or its target branch).
 * If `author` or `committer` is NULL, falls back to `user.name`/`user.email` in `.git/config`.
 * If `author->time == 0` (or `committer->time == 0`), uses current UTC time.
 */
GP_API gp_error_t gp_commit(
    const gp_repo      *repo,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_oid             *out_commit_oid
);

/* ============================================================================
 * History (git log)
 * ============================================================================ */

typedef struct gp_log_entry {
    gp_oid        oid;
    gp_commit_obj commit;
} gp_log_entry;

typedef struct gp_log_list {
    gp_log_entry *entries;
    size_t        count;
    size_t        cap;
} gp_log_list;

/**
 * Walk commit history starting at `start_rev` (or "HEAD" if NULL) in reverse
 * chronological order (committer timestamp descending, deduplicated across merges).
 * Pass `max_count == 0` for unlimited history.
 */
GP_API gp_error_t gp_log(
    const gp_repo *repo,
    const char    *start_rev,
    size_t         max_count,
    gp_log_list   *out
);

/**
 * Free a gp_log_list and all owned commit objects.
 */
GP_API void gp_log_list_free(gp_log_list *list);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OPS_H */
