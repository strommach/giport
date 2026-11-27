# Quickstart Walkthrough

This walkthrough initializes a repository, stages files, inspects status, commits, creates a branch, makes a diverging change, diffs, and merges — using only `dist/gitport.h`.

```c
#define GITPORT_IMPLEMENTATION
#include "gitport.h"

#include <stdio.h>
#include <stdlib.h>

static void write_text(const char *path, const char *text) {
    FILE *fp = fopen(path, "wb");
    if (fp) {
        fputs(text, fp);
        fclose(fp);
    }
}

int main(void) {
    gp_repo *repo = NULL;
    gp_oid c1, c2, merge_oid;
    gp_signature sig = {
        .name = "Jane Doe",
        .email = "jane@example.com",
        .time = 0,               /* 0 = current UTC timestamp */
        .tz_offset_minutes = 0
    };

    /* 1. Initialize a new repository */
    if (gp_repo_init(&repo, "./demo_repo", false) != GP_OK) {
        fprintf(stderr, "init failed: %s\n", gp_last_error());
        return 1;
    }

    /* 2. Create files and stage everything */
    write_text("./demo_repo/README.md", "# Demo Project\nLine 2\n");
    if (gp_add(repo, ".") != GP_OK) {
        fprintf(stderr, "add failed: %s\n", gp_last_error());
        gp_repo_free(repo);
        return 1;
    }

    /* 3. Inspect status before committing */
    gp_status_list st;
    if (gp_status(repo, false, &st) == GP_OK) {
        for (size_t i = 0; i < st.count; i++) {
            printf("status: %s (flags=0x%x)\n", st.entries[i].path, st.entries[i].flags);
        }
        gp_status_list_free(&st);
    }

    /* 4. Create initial commit */
    if (gp_commit(repo, "feat: initial commit", &sig, &sig, &c1) != GP_OK) {
        fprintf(stderr, "commit failed: %s\n", gp_last_error());
        gp_repo_free(repo);
        return 1;
    }

    /* 5. Branch, checkout, modify, and commit */
    gp_branch_create(repo, "feature", "HEAD", false);
    gp_checkout(repo, "feature", false);
    write_text("./demo_repo/README.md", "# Demo Project\nLine 2\nAdded on feature!\n");
    gp_add(repo, "README.md");
    gp_commit(repo, "feat: expand README", &sig, &sig, &c2);

    /* 6. Switch back to main and fast-forward merge */
    gp_checkout(repo, "main", false);
    gp_merge_status_t mstatus;
    if (gp_merge(repo, "feature", NULL, &sig, &sig, &mstatus, &merge_oid) == GP_OK) {
        char hex[GP_OID_HEX_SIZE];
        gp_oid_to_hex(&merge_oid, hex);
        printf("Merged! status=%d head=%s\n", (int)mstatus, hex);
    }

    /* 7. Walk commit history */
    gp_log_list log;
    if (gp_log(repo, "HEAD", 10, &log) == GP_OK) {
        for (size_t i = 0; i < log.count; i++) {
            char hex[GP_OID_HEX_SIZE];
            gp_oid_to_hex(&log.entries[i].oid, hex);
            printf("%.7s %s", hex, log.entries[i].commit.message);
        }
        gp_log_list_free(&log);
    }

    gp_repo_free(repo);
    return 0;
}
```

Compile and run:

```sh
cc -std=c99 -Idist quickstart.c -o quickstart && ./quickstart
```

You can inspect `./demo_repo` immediately with `git -C ./demo_repo log` and `git -C ./demo_repo fsck --full --strict`.
