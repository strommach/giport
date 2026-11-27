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

/* ============================================================================
 * Branches & Tags
 * ============================================================================ */

/**
 * List local branch short names (without "refs/heads/"). Free with gp_ref_list_free().
 */
GP_API gp_error_t gp_branch_list(const gp_repo *repo, char ***out_names, size_t *out_count);

/**
 * Get the current branch short name (caller must free `*out_name`).
 * Returns GP_ERR_NOT_FOUND if HEAD is detached.
 */
GP_API gp_error_t gp_branch_current(const gp_repo *repo, char **out_name);

/**
 * Create a new local branch pointing to `start_rev` (or "HEAD" if NULL).
 */
GP_API gp_error_t gp_branch_create(
    const gp_repo *repo,
    const char    *name,
    const char    *start_rev,
    bool           force
);

/**
 * Delete a local branch (fails if it is the currently checked-out branch).
 */
GP_API gp_error_t gp_branch_delete(const gp_repo *repo, const char *name);

/**
 * Rename a local branch (updates HEAD if renaming the current branch).
 */
GP_API gp_error_t gp_branch_rename(
    const gp_repo *repo,
    const char    *old_name,
    const char    *new_name,
    bool           force
);

/**
 * List tag short names (without "refs/tags/"). Free with gp_ref_list_free().
 */
GP_API gp_error_t gp_tag_list(const gp_repo *repo, char ***out_names, size_t *out_count);

/**
 * Create a lightweight tag pointing to `target_rev` (or "HEAD" if NULL).
 */
GP_API gp_error_t gp_tag_create_lightweight(
    const gp_repo *repo,
    const char    *name,
    const char    *target_rev,
    bool           force
);

/**
 * Create an annotated tag object and ref pointing to `target_rev` (or "HEAD" if NULL).
 */
GP_API gp_error_t gp_tag_create_annotated(
    const gp_repo      *repo,
    const char         *name,
    const char         *target_rev,
    const char         *message,
    const gp_signature *tagger,
    bool                force,
    gp_oid             *out_tag_oid
);

/**
 * Delete a tag reference.
 */
GP_API gp_error_t gp_tag_delete(const gp_repo *repo, const char *name);

/* ============================================================================
 * Checkout & Reset
 * ============================================================================ */

typedef enum gp_reset_mode_t {
    GP_RESET_SOFT  = 0,
    GP_RESET_MIXED = 1,
    GP_RESET_HARD  = 2
} gp_reset_mode_t;

/**
 * Switch branches or detach HEAD to `target` (branch name, tag, or commit rev).
 * Rejects with GP_ERR_DIRTY if tracked changes exist unless `force` is true.
 */
GP_API gp_error_t gp_checkout(const gp_repo *repo, const char *target, bool force);

/**
 * Reset current HEAD (and optionally index / working tree) to `target_rev`.
 */
GP_API gp_error_t gp_reset(const gp_repo *repo, const char *target_rev, gp_reset_mode_t mode);

/* ============================================================================
 * Merge (Merge-Base LCA, Fast-Forward, and 3-Way Merge)
 * ============================================================================ */

typedef enum gp_merge_status_t {
    GP_MERGE_UP_TO_DATE   = 0,
    GP_MERGE_FAST_FORWARD = 1,
    GP_MERGE_COMMITTED    = 2,
    GP_MERGE_CONFLICT     = 3
} gp_merge_status_t;

/**
 * Find the lowest common ancestor (merge-base) commit between `rev_a` and `rev_b`.
 */
GP_API gp_error_t gp_merge_base(
    const gp_repo *repo,
    const char    *rev_a,
    const char    *rev_b,
    gp_oid        *out_base_oid
);

/**
 * Merge `their_rev` into current HEAD.
 * Performs fast-forward when possible, otherwise runs a 3-way tree & line-level merge.
 * On conflict: writes conflict markers to workdir, records stages 1/2/3 in index,
 * writes MERGE_HEAD/MERGE_MSG, sets `*out_status = GP_MERGE_CONFLICT`, and returns GP_ERR_CONFLICT.
 */
GP_API gp_error_t gp_merge(
    const gp_repo      *repo,
    const char         *their_rev,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_merge_status_t  *out_status,
    gp_oid             *out_commit_oid
);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OPS_H */
