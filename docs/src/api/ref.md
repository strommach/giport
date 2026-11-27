# References & Revision Resolution (`ref.h`)

Header: `include/gitport/ref.h`

---

## Types

```c
typedef enum gp_ref_type_t {
    GP_REF_DIRECT   = 1,
    GP_REF_SYMBOLIC = 2
} gp_ref_type_t;

typedef struct gp_ref {
    char         *name;
    gp_ref_type_t type;
    gp_oid        oid;           /* Valid when type == GP_REF_DIRECT */
    char         *symref_target; /* Valid when type == GP_REF_SYMBOLIC */
} gp_ref;
```

---

## Lookup & Resolution

```c
GP_API gp_error_t gp_ref_lookup(const gp_repo *repo, const char *name, gp_ref *out);
GP_API gp_error_t gp_ref_resolve(const gp_repo *repo, const char *name, gp_oid *out_oid);
GP_API gp_error_t gp_ref_dwim(const gp_repo *repo, const char *spec, gp_oid *out_oid);
```

- **`gp_ref_lookup()`**: Reads a loose reference at `<git_dir>/<name>`, or falls back to `<git_dir>/packed-refs`. Does not dereference symbolic refs.
- **`gp_ref_resolve()`**: Follows symbolic refs recursively (up to depth 16) to obtain the final target `gp_oid`.
- **`gp_ref_dwim()`** (*"Do What I Mean"*): Resolves user-friendly revision specifiers:
  - Full 40-hex SHA-1 OIDs
  - `HEAD`, full ref names (`refs/heads/main`), short branch/tag/remote names (`main`, `v1.0`)
  - Parent traversal suffixes: `~N` (first-parent ancestry, e.g. `HEAD~3`) and `^N` (Nth parent of a merge commit, e.g. `HEAD^2`, or `^0` to peel an annotated tag to its commit).

---

## Mutations & Listing

```c
GP_API gp_error_t gp_ref_write_direct(
    const gp_repo      *repo,
    const char         *name,
    const gp_oid       *oid,
    const char         *reflog_msg,
    const gp_signature *sig
);

GP_API gp_error_t gp_ref_write_symbolic(
    const gp_repo *repo,
    const char    *name,
    const char    *target
);

GP_API gp_error_t gp_ref_delete(const gp_repo *repo, const char *name);

GP_API gp_error_t gp_ref_list(
    const gp_repo *repo,
    const char    *prefix,
    char        ***out_names,
    size_t        *out_count
);

GP_API void gp_ref_free(gp_ref *ref);
GP_API void gp_ref_list_free(char **names, size_t count);
```

- `gp_ref_write_direct()` updates the loose ref atomically via `.lock` and appends an entry to `.git/logs/<name>` when `reflog_msg` is non-NULL.
- `gp_ref_delete()` removes both loose refs and matching entries (plus peeled `^...` lines) from `packed-refs`.
- `gp_ref_list()` merges loose refs and `packed-refs`, filters by `prefix` (e.g. `"refs/heads/"`), deduplicates, and sorts alphabetically.
