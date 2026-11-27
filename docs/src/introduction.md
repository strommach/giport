# Introduction

**`gitport`** is a lightweight, zero-dependency, pure **C99** library for managing Git repositories and executing Git operations directly from code — without shelling out to the `git` CLI or linking against heavy external dependencies.

It is distributed in two synchronized forms:

1. **Single-Header Library (`dist/gitport.h`)**: An stb-style drop-in header (`#define GITPORT_IMPLEMENTATION`). Copy one file into any C99 or C++11+ project and start using Git natively.
2. **Modular C Library (`include/gitport/` + `src/`)**: Builds as a static library (`libgitport.a`) or shared library (`libgitport.dylib` / `libgitport.so`) with a strict C ABI suitable for FFI bindings from Rust, Python, Zig, Go, Lua, C#, and more.

---

## Why `gitport`?

Shelling out to `git` from application code is fragile: you have to escape arguments, parse human-oriented stdout/stderr text, handle missing `git` binaries on end-user machines, and spawn OS processes for every metadata query.

`gitport` reads and writes `.git` data structures directly in pure C99, giving you typed C structs, explicit error codes, and full on-disk interoperability with the official `git` CLI (`git fsck --full --strict`, `git status`, `git log`, `git gc`).

---

## v1.0 Feature Overview

| Capability | Details |
| :--- | :--- |
| **Zero Dependencies** | Self-contained RFC 3174 SHA-1 and RFC 1950/1951 zlib inflate & deflate |
| **Cross-Platform** | macOS, Linux, and Windows via a minimal POSIX/Win32 OS abstraction layer |
| **Repositories** | `init` (normal & bare), `open` (workdir, `.git`, gitfile, bare), `discover` |
| **Object Database** | Loose object read/write/hash + `.pack`/`.idx` v2 packfile reading (`OFS_DELTA` & `REF_DELTA`) |
| **Object Models** | Full parsers & serializers for `blob`, `tree` (canonical Git sorting), `commit`, and annotated `tag` |
| **References** | Loose refs, symbolic refs (`HEAD`), `packed-refs`, reflogs, DWIM (`HEAD~1`, `main^`) |
| **Configuration** | `.git/config` INI parser, typed getters, mutators, atomic writer |
| **Staging & Status** | Git index v2/v3 binary reader/writer (stages 0–3), `.gitignore` matcher, `gp_status` |
| **Core Workflow** | `gp_add`, `gp_remove`, `gp_commit`, `gp_log` (merge-aware reverse chronological walker) |
| **Diffing** | Myers O(ND) line-level diff, tree/index/workdir diffs, unified diff formatter |
| **Branching & Merge** | `gp_branch_*`, `gp_tag_*`, `gp_checkout`, `gp_reset` (`SOFT`/`MIXED`/`HARD`), `gp_merge_base`, `gp_merge` (fast-forward + 3-way merge with conflict markers & index stages) |

---

## Future Roadmap (v2.0+)

Planned extensions beyond v1.0:
- Pluggable network transport callbacks (Smart HTTP/HTTPS & SSH)
- Packfile creation and delta compression
- `gp_clone`, `gp_fetch`, `gp_pull`, `gp_push`
- `gp_stash`, submodules, and SHA-256 object format support
