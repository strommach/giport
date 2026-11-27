#ifndef GITPORT_REPO_H
#define GITPORT_REPO_H

#include "common.h"
#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Opaque Git repository handle.
 */
typedef struct gp_repo gp_repo;

/**
 * Initialize a new Git repository at `path`.
 * If `bare` is false, creates `<path>/.git/...`; otherwise creates a bare repository directly in `path`.
 * Default initial branch is `main`.
 */
GP_API gp_error_t gp_repo_init(gp_repo **out, const char *path, bool bare);

/**
 * Open an existing Git repository at `path` (either a working directory containing `.git`,
 * a `.git` directory directly, a gitfile `.git` pointing to a gitdir, or a bare repo).
 */
GP_API gp_error_t gp_repo_open(gp_repo **out, const char *path);

/**
 * Discover and open a Git repository by walking upward from `start_path`
 * (or the current working directory if `start_path` is NULL).
 */
GP_API gp_error_t gp_repo_discover(gp_repo **out, const char *start_path);

/**
 * Free a repository handle and all associated resources.
 */
GP_API void gp_repo_free(gp_repo *repo);

/**
 * Return the path to the `.git` directory (or repo root for bare repos).
 */
GP_API const char *gp_repo_git_dir(const gp_repo *repo);

/**
 * Return the working tree root directory, or NULL if the repository is bare.
 */
GP_API const char *gp_repo_workdir(const gp_repo *repo);

/**
 * Return the path to `<git_dir>/objects`.
 */
GP_API const char *gp_repo_objects_dir(const gp_repo *repo);

/**
 * Return true if the repository is bare.
 */
GP_API bool gp_repo_is_bare(const gp_repo *repo);

/**
 * Load (or reload) the repository's `.git/config` into `out_cfg`.
 */
GP_API gp_error_t gp_repo_load_config(const gp_repo *repo, gp_config *out_cfg);

/**
 * Save `cfg` back to the repository's `.git/config`.
 */
GP_API gp_error_t gp_repo_save_config(const gp_repo *repo, const gp_config *cfg);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_REPO_H */
