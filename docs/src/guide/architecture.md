# Architecture & Design

`gitport` is structured as a strict **6-layer stack**. Each layer only depends on layers below it, which keeps modules small, testable in isolation, and cleanly amalgamated into `dist/gitport.h`.

```text
┌─────────────────────────────────────────────────────────────────────────┐
│ Layer 5: High-Level Operations                                          │
│   ops.c (add, remove, commit, log, branch, tag, checkout, reset)        │
│   merge.c (merge-base LCA, fast-forward, 3-way merge & conflicts)       │
│   diff.c (Myers O(ND) diff, tree/index/workdir diff, unified format)    │
│   status.c (HEAD <-> Index <-> Workdir comparison)                      │
├─────────────────────────────────────────────────────────────────────────┤
│ Layer 4: Staging & Ignore Rules                                         │
│   index.c (DIRC v2/v3 reader/writer, recursive tree builder/reader)     │
│   ignore.c (.gitignore & .git/info/exclude glob matcher)                │
├─────────────────────────────────────────────────────────────────────────┤
│ Layer 3: Repository, References & Configuration                         │
│   repo.c (init, open, gitfile resolution, discover)                     │
│   ref.c (loose refs, symrefs, packed-refs, reflogs, DWIM ~N / ^)        │
│   config.c (INI parser/writer with section & subsection support)        │
├─────────────────────────────────────────────────────────────────────────┤
│ Layer 2: Object Database & Structured Objects                           │
│   odb.c (loose object read/write/hash + packfile fallback)              │
│   pack.c (.idx v2 binary search + .pack OFS_DELTA / REF_DELTA decoder)  │
│   object.c (blob, tree w/ canonical sorting, commit, annotated tag)     │
├─────────────────────────────────────────────────────────────────────────┤
│ Layer 1: Embedded Zero-Dependency Primitives                            │
│   sha1.c (RFC 3174 SHA-1 + gp_oid hex/binary helpers)                   │
│   zlib.c (RFC 1950/1951 inflate + LZ77 fixed-Huffman deflate + Adler32) │
│   buf.c (growable binary/text buffers + cross-platform path helpers)    │
├─────────────────────────────────────────────────────────────────────────┤
│ Layer 0: OS Abstraction & Atomic Lockfiles                              │
│   platform.c (POSIX / Win32 I/O, stat, dir walk, .lock atomic rename)   │
│   error.c (error codes, names, formatted error message buffer)          │
└─────────────────────────────────────────────────────────────────────────┘
```

---

## Key Engineering Choices

### 1. Modular Source + Automated Single-Header Amalgamation
Maintaining a single multi-thousand-line header by hand is error-prone. Instead, `gitport` is authored in clean modular `.h` / `.c` files and amalgamated deterministically by `tools/amalgamate.py` into `dist/gitport.h`.

Internal functions are annotated with `GP_INTERNAL`:
- In modular library builds, `GP_INTERNAL` expands to hidden-visibility `extern` linkage.
- In single-header builds (`GITPORT_AMALGAMATED`), `GP_INTERNAL` expands to `static`, preventing internal helper symbols from leaking into the host application's symbol table.

### 2. Crash-Safe Atomic Writes
Every critical Git file mutation (`.git/index`, `.git/config`, loose refs, `packed-refs`, loose objects) goes through `gp_lockfile`:
1. Acquire `<target>.lock` exclusively (`O_CREAT | O_EXCL` on POSIX, `CREATE_NEW` on Windows). If another process holds the lock, fail safely with `GP_ERR_LOCKED`.
2. Write the complete payload to the lockfile.
3. Close and atomically rename `<target>.lock` over `<target>`.
4. On any error, `gp_lockfile_rollback()` closes and unlinks the `.lock` file, leaving the original file intact.

### 3. Bidirectional Git CLI Compatibility
`gitport` treats the official `git` CLI as the source of truth for on-disk formats:
- Tree entries follow Git's exact directory sorting rule (virtual trailing `'/'` for mode `040000`).
- Packfile reading supports `.idx` v2 fanout tables, 64-bit large offsets, and arbitrary-depth `OFS_DELTA` and `REF_DELTA` chains.
- Index files validate and emit the trailing 20-byte SHA-1 checksum and 8-byte entry alignment padding.
