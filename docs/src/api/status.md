# Working Tree Status (`status.h`)

Header: `include/gitport/status.h`

Compares `HEAD` tree ↔ Staging Index ↔ Working Tree while honoring `.gitignore` and `.git/info/exclude`.

---

## Status Bitmask Flags

```c
#define GP_STATUS_CURRENT        0u
#define GP_STATUS_INDEX_NEW      (1u << 0) /* Staged new file */
#define GP_STATUS_INDEX_MODIFIED (1u << 1) /* Staged modification */
#define GP_STATUS_INDEX_DELETED  (1u << 2) /* Staged deletion */
#define GP_STATUS_WT_NEW         (1u << 3) /* Untracked file */
#define GP_STATUS_WT_MODIFIED    (1u << 4) /* Unstaged modification */
#define GP_STATUS_WT_DELETED     (1u << 5) /* Unstaged deletion */
#define GP_STATUS_CONFLICTED     (1u << 6) /* Unresolved merge conflict */
#define GP_STATUS_IGNORED        (1u << 7) /* Ignored untracked file */
```

A single path can have multiple bits set simultaneously (for example, `GP_STATUS_INDEX_MODIFIED | GP_STATUS_WT_MODIFIED` when a file is staged and then edited again in the working tree).

---

## Types & Functions

```c
typedef struct gp_status_entry {
    char    *path;
    uint32_t flags;
} gp_status_entry;

typedef struct gp_status_list {
    gp_status_entry *entries;
    size_t           count;
    size_t           cap;
} gp_status_list;

GP_API gp_error_t gp_status(const gp_repo *repo, bool include_ignored, gp_status_list *out_list);
GP_API uint32_t   gp_status_find(const gp_status_list *list, const char *path);
GP_API void       gp_status_list_free(gp_status_list *list);
```

- Entries in `out_list` are sorted alphabetically by `path`.
- Clean tracked files are omitted (`out_list->count == 0` means a completely clean repository).
- Set `include_ignored = true` to include ignored untracked files with `GP_STATUS_IGNORED`.
