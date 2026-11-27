# gitport — Portable Zero-Dependency C99 Git Library

`gitport` is a lightweight, zero-dependency, pure **C99** library for managing Git repositories and performing Git operations directly from code — distributed both as a **modular C library** (`libgitport.a` / `.dylib` / `.so`) and an **stb-style single-header library** (`dist/gitport.h`).

No `git` CLI subprocesses. No external `zlib`, `openssl`, or `libgit2` dependencies. 100% on-disk compatible with `git fsck --full --strict`.

## Highlights

- **Single-Header Drop-In**: Copy [dist/gitport.h](dist/gitport.h) into any C99 or C++11+ project (`#define GITPORT_IMPLEMENTATION`).
- **Zero Dependencies**: Includes embedded RFC 3174 SHA-1 and RFC 1950/1951 zlib inflate & deflate.
- **Cross-Platform**: macOS, Linux, and Windows via a minimal POSIX/Win32 OS abstraction and atomic `.lock` file writes.
- **Complete Local Git Workflow (v1.0)**:
  - Repository `init` (normal & bare), `open` (workdir, `.git`, gitfile, bare), `discover`
  - Loose ODB read/write/hash + `.pack`/`.idx` v2 packfile reading (`OFS_DELTA` & `REF_DELTA`)
  - `blob`, `tree` (canonical Git sorting), `commit`, and annotated `tag` parsers/serializers
  - Loose, symbolic, and `packed-refs` resolution, reflogs, and DWIM (`HEAD~1`, `main^`)
  - `.git/config` INI parser/writer & `.gitignore` glob matcher
  - Git index v2/v3 binary reader/writer (conflict stages 0–3)
  - `gp_status`, `gp_add`, `gp_remove`, `gp_commit`, `gp_log`
  - Myers O(ND) line-level `gp_diff` & unified diff formatter
  - `gp_branch_*`, `gp_tag_*`, `gp_checkout`, `gp_reset` (`SOFT`/`MIXED`/`HARD`), `gp_merge_base`, `gp_merge` (fast-forward & 3-way merge with conflict markers)

## Quickstart (Single-Header)

```c
#define GITPORT_IMPLEMENTATION
#include "gitport.h"
#include <stdio.h>

int main(void) {
    gp_repo *repo = NULL;
    if (gp_repo_init(&repo, "./demo_repo", false) != GP_OK) {
        fprintf(stderr, "init failed: %s\n", gp_last_error());
        return 1;
    }

    gp_add(repo, ".");

    gp_signature author = { "Jane Doe", "jane@example.com", 0, 0 };
    gp_oid commit_oid;
    gp_commit(repo, "feat: initial commit", &author, &author, &commit_oid);

    char hex[GP_OID_HEX_SIZE];
    gp_oid_to_hex(&commit_oid, hex);
    printf("Committed %s\n", hex);

    gp_repo_free(repo);
    return 0;
}
```

Compile directly with zero extra flags:

```sh
cc -std=c99 -Idist main.c -o demo
```

## Build, Test & Documentation

```sh
make all      # Build libgitport.a, libgitport.dylib/.so, and regenerate dist/gitport.h
make test     # Run all 19 unit & git-CLI interop test suites + C99/C++11 single-header tests (ASan + UBSan)
make docs     # Build the full mdBook documentation website in docs/book/
```

To browse the full documentation book locally with live reload:

```sh
mdbook serve docs --open
```

## License

MIT License — see [LICENSE.txt](LICENSE.txt).
