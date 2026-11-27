# Common Git Workflows

Practical recipes for everyday repository automation using `gitport`.

---

## 1. Discovering a Repository and Reading Config

```c
gp_repo *repo = NULL;
if (gp_repo_discover(&repo, NULL) != GP_OK) { /* NULL = start from CWD */
    fprintf(stderr, "Not inside a git repository: %s\n", gp_last_error());
    return 1;
}

gp_config cfg;
if (gp_repo_load_config(repo, &cfg) == GP_OK) {
    const char *user = gp_config_get(&cfg, "user", NULL, "name");
    const char *origin = gp_config_get(&cfg, "remote", "origin", "url");
    printf("User: %s\nOrigin: %s\n", user ? user : "(unset)", origin ? origin : "(none)");
    gp_config_free(&cfg);
}
gp_repo_free(repo);
```

---

## 2. Inspecting Unstaged & Staged Diffs

```c
gp_diff diff;
char *patch = NULL;

/* Unstaged working tree changes (equivalent to `git diff`) */
if (gp_diff_index_to_workdir(repo, &diff) == GP_OK) {
    if (gp_diff_format_unified(&diff, 3, &patch) == GP_OK) {
        printf("%s", patch);
        free(patch);
    }
    gp_diff_free(&diff);
}

/* Staged changes (equivalent to `git diff --cached`) */
if (gp_diff_head_to_index(repo, &diff) == GP_OK) {
    printf("Staged files changed: %zu\n", diff.count);
    gp_diff_free(&diff);
}
```

---

## 3. Safe Branch Switching & Resetting

```c
/* Create a topic branch from HEAD~1 */
gp_branch_create(repo, "hotfix", "HEAD~1", false);

/* Switch to it (fails with GP_ERR_DIRTY if tracked files have uncommitted edits) */
if (gp_checkout(repo, "hotfix", false) == GP_ERR_DIRTY) {
    fprintf(stderr, "Please commit or discard changes before switching branches.\n");
}

/* Soft reset: move branch pointer back 1 commit, keep index & workdir */
gp_reset(repo, "HEAD~1", GP_RESET_SOFT);

/* Mixed reset: move branch pointer & reset index, keep workdir */
gp_reset(repo, "HEAD~1", GP_RESET_MIXED);

/* Hard reset: move branch pointer, reset index AND working tree */
gp_reset(repo, "HEAD~1", GP_RESET_HARD);
```

---

## 4. Handling 3-Way Merge Conflicts

```c
gp_merge_status_t status;
gp_oid merge_oid;
gp_error_t err = gp_merge(repo, "feature", "Merge feature", &sig, &sig, &status, &merge_oid);

if (err == GP_ERR_CONFLICT && status == GP_MERGE_CONFLICT) {
    /* Conflicted files in workdir now contain standard <<<<<<< / ======= / >>>>>>> markers,
       and .git/index records stages 1 (base), 2 (ours), 3 (theirs). */
    gp_status_list st;
    if (gp_status(repo, false, &st) == GP_OK) {
        for (size_t i = 0; i < st.count; i++) {
            if (st.entries[i].flags & GP_STATUS_CONFLICTED) {
                printf("CONFLICT: %s\n", st.entries[i].path);
            }
        }
        gp_status_list_free(&st);
    }
    /* After resolving the file on disk, call gp_add(repo, path) to clear conflict stages
       and gp_commit(...) to complete the merge. */
}
```

---

## 5. Creating Lightweight and Annotated Tags

```c
/* Lightweight tag */
gp_tag_create_lightweight(repo, "v1.0.0-rc1", "HEAD", false);

/* Annotated tag object */
gp_oid tag_oid;
gp_tag_create_annotated(repo, "v1.0.0", "HEAD", "Release v1.0.0", &sig, false, &tag_oid);
```
