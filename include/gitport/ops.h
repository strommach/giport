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

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_OPS_H */
