# Error Handling & Memory Ownership

## Error Codes (`gp_error_t`)

Every fallible `gitport` function returns a `gp_error_t`:
- `GP_OK` (`0`) indicates success.
- Negative values indicate failure, and record a detailed message retrievable via `gp_last_error()`.

| Code | Value | Meaning |
| :--- | :---: | :--- |
| `GP_OK` | `0` | Operation succeeded |
| `GP_ERR_GENERIC` | `-1` | Unspecified internal error |
| `GP_ERR_INVALID_ARG` | `-2` | NULL pointer, empty name, or invalid argument |
| `GP_ERR_NOMEM` | `-3` | Heap allocation failed |
| `GP_ERR_IO` | `-4` | Filesystem open/read/write/rename failure |
| `GP_ERR_NOT_FOUND` | `-5` | Object, ref, file, or config entry not found |
| `GP_ERR_EXISTS` | `-6` | Target branch or tag already exists (`force == false`) |
| `GP_ERR_NOT_A_REPO` | `-7` | Directory is not a valid Git repository |
| `GP_ERR_CORRUPT` | `-8` | Malformed object, index, packfile, or config syntax |
| `GP_ERR_ZLIB` | `-9` | Corrupt zlib stream or Adler-32 checksum mismatch |
| `GP_ERR_LOCKED` | `-10` | `.lock` file already held by another writer |
| `GP_ERR_DIRTY` | `-11` | Operation refused because working tree/index has uncommitted changes |
| `GP_ERR_CONFLICT` | `-12` | Merge produced conflicts (or index has unresolved conflict stages) |
| `GP_ERR_AMBIGUOUS` | `-13` | Revision specifier is ambiguous |
| `GP_ERR_UNSUPPORTED` | `-14` | Unsupported repository or index format version |

### Recommended Error Checking Pattern

```c
gp_error_t err = gp_checkout(repo, "feature", false);
if (err != GP_OK) {
    fprintf(stderr, "[%s] %s\n", gp_error_name(err), gp_last_error());
}
```

---

## Memory Ownership Rules

`gitport` follows simple, consistent C ownership conventions:

1. **Paired Free Functions**: Every struct populated by a `gitport` API has a matching `*_free()` function that safely handles zero-initialized structs and sets internal pointers to `NULL` (idempotent on double-free):
   - `gp_repo *` → `gp_repo_free(repo)`
   - `gp_raw_object` → `gp_raw_object_free(&obj)`
   - `gp_tree` → `gp_tree_free(&tree)`
   - `gp_commit_obj` → `gp_commit_free(&commit)`
   - `gp_tag_obj` → `gp_tag_free(&tag)`
   - `gp_signature` → `gp_signature_free(&sig)`
   - `gp_config` → `gp_config_free(&cfg)`
   - `gp_ref` → `gp_ref_free(&ref)`
   - `char **names` (from `gp_ref_list`, `gp_branch_list`, `gp_tag_list`) → `gp_ref_list_free(names, count)`
   - `gp_index` → `gp_index_free(&idx)`
   - `gp_status_list` → `gp_status_list_free(&st)`
   - `gp_log_list` → `gp_log_list_free(&log)`
   - `gp_diff` → `gp_diff_free(&diff)`
   - `gp_diff_line *` → `gp_diff_lines_free(lines, count)`

2. **Plain Heap Buffers**: Functions returning raw `uint8_t **` or `char **` buffers (`gp_tree_serialize`, `gp_commit_serialize`, `gp_tag_serialize`, `gp_diff_format_unified`, `gp_branch_current`) transfer ownership to the caller; release them with standard `free()`.

3. **Borrowed Pointers**: Accessors like `gp_repo_git_dir()`, `gp_repo_workdir()`, `gp_config_get()`, and `gp_tree_find()` return pointers borrowed from their parent struct — do **not** `free()` them, and do not use them after freeing the parent struct.
