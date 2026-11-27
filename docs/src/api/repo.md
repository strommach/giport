# Repository Management (`repo.h`)

Header: `include/gitport/repo.h`

`gp_repo` is an opaque handle representing an opened or initialized Git repository.

---

## Lifecycle Functions

```c
GP_API gp_error_t gp_repo_init(gp_repo **out, const char *path, bool bare);
GP_API gp_error_t gp_repo_open(gp_repo **out, const char *path);
GP_API gp_error_t gp_repo_discover(gp_repo **out, const char *start_path);
GP_API void       gp_repo_free(gp_repo *repo);
```

### `gp_repo_init`
Creates a standard Git repository structure at `path`:
- Directories: `objects/info`, `objects/pack`, `refs/heads`, `refs/tags`.
- `HEAD`: initialized to `ref: refs/heads/main\n` (if not already present — safe to re-init).
- `config`: initialized with `repositoryformatversion = 0`, `filemode = true`, `bare = false|true`, and `logallrefupdates = true` (for non-bare repos).

### `gp_repo_open`
Opens an existing repository. Supports:
- Working directories containing a `.git/` directory.
- Working directories containing a `.git` **gitfile** (`gitdir: <path>`, used by submodules and worktrees).
- Direct `.git/` paths and bare repositories.

Returns `GP_ERR_NOT_A_REPO` if no valid repository is found at `path`.

### `gp_repo_discover`
Walks upward through parent directories starting at `start_path` (or the current working directory if `start_path` is `NULL`) until a valid Git repository is found.

---

## Metadata Accessors

```c
GP_API const char *gp_repo_git_dir(const gp_repo *repo);
GP_API const char *gp_repo_workdir(const gp_repo *repo);
GP_API const char *gp_repo_objects_dir(const gp_repo *repo);
GP_API bool        gp_repo_is_bare(const gp_repo *repo);
```

All returned strings are borrowed from `repo` and remain valid until `gp_repo_free(repo)`. `gp_repo_workdir()` returns `NULL` for bare repositories.

---

## Repository Config Helpers

```c
GP_API gp_error_t gp_repo_load_config(const gp_repo *repo, gp_config *out_cfg);
GP_API gp_error_t gp_repo_save_config(const gp_repo *repo, const gp_config *cfg);
```

Convenience wrappers over `gp_config_load()` and `gp_config_save()` targeting `<git_dir>/config`.
