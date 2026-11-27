# High-Level Operations (`ops.h`)

Header: `include/gitport/ops.h`

---

## Staging & Committing

```c
GP_API gp_error_t gp_add(const gp_repo *repo, const char *rel_path);
GP_API gp_error_t gp_remove(const gp_repo *repo, const char *rel_path, bool remove_from_workdir);
GP_API gp_error_t gp_commit(
    const gp_repo      *repo,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_oid             *out_commit_oid
);
```

- `gp_add(repo, ".")` recursively stages all non-ignored files and removes tracked files that were deleted from disk.
- `gp_commit()` builds a tree from `.git/index`, resolves `author`/`committer` from `.git/config` if `NULL`, uses `gp_time_now_utc()` if `time == 0`, writes the commit object, updates the active branch ref (or detached `HEAD`), and appends a reflog entry.

---

## Commit History (`gp_log`)

```c
typedef struct gp_log_entry {
    gp_oid        oid;
    gp_commit_obj commit;
} gp_log_entry;

typedef struct gp_log_list {
    gp_log_entry *entries;
    size_t        count;
    size_t        cap;
} gp_log_list;

GP_API gp_error_t gp_log(const gp_repo *repo, const char *start_rev, size_t max_count, gp_log_list *out);
GP_API void       gp_log_list_free(gp_log_list *list);
```

Walks the commit DAG in reverse chronological order (committer timestamp descending), deduplicating commits across merge branches. Pass `start_rev = NULL` for `"HEAD"` and `max_count = 0` for unlimited history.

---

## Branches & Tags

```c
GP_API gp_error_t gp_branch_list(const gp_repo *repo, char ***out_names, size_t *out_count);
GP_API gp_error_t gp_branch_current(const gp_repo *repo, char **out_name);
GP_API gp_error_t gp_branch_create(const gp_repo *repo, const char *name, const char *start_rev, bool force);
GP_API gp_error_t gp_branch_delete(const gp_repo *repo, const char *name);
GP_API gp_error_t gp_branch_rename(const gp_repo *repo, const char *old_name, const char *new_name, bool force);

GP_API gp_error_t gp_tag_list(const gp_repo *repo, char ***out_names, size_t *out_count);
GP_API gp_error_t gp_tag_create_lightweight(const gp_repo *repo, const char *name, const char *target_rev, bool force);
GP_API gp_error_t gp_tag_create_annotated(
    const gp_repo *repo, const char *name, const char *target_rev,
    const char *message, const gp_signature *tagger, bool force, gp_oid *out_tag_oid
);
GP_API gp_error_t gp_tag_delete(const gp_repo *repo, const char *name);
```

---

## Checkout & Reset

```c
typedef enum gp_reset_mode_t {
    GP_RESET_SOFT  = 0,
    GP_RESET_MIXED = 1,
    GP_RESET_HARD  = 2
} gp_reset_mode_t;

GP_API gp_error_t gp_checkout(const gp_repo *repo, const char *target, bool force);
GP_API gp_error_t gp_reset(const gp_repo *repo, const char *target_rev, gp_reset_mode_t mode);
```

- `gp_checkout()` attaches `HEAD` symbolically if `refs/heads/<target>` exists, otherwise detaches `HEAD`. Refuses with `GP_ERR_DIRTY` if uncommitted tracked changes exist unless `force == true`.

---

## Merge & Merge-Base

```c
typedef enum gp_merge_status_t {
    GP_MERGE_UP_TO_DATE   = 0,
    GP_MERGE_FAST_FORWARD = 1,
    GP_MERGE_COMMITTED    = 2,
    GP_MERGE_CONFLICT     = 3
} gp_merge_status_t;

GP_API gp_error_t gp_merge_base(const gp_repo *repo, const char *rev_a, const char *rev_b, gp_oid *out_base_oid);

GP_API gp_error_t gp_merge(
    const gp_repo      *repo,
    const char         *their_rev,
    const char         *message,
    const gp_signature *author,
    const gp_signature *committer,
    gp_merge_status_t  *out_status,
    gp_oid             *out_commit_oid
);
```
