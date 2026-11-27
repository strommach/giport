# Git On-Disk Formats in `gitport`

This chapter documents how `gitport` reads and writes Git's binary and text formats directly in pure C99.

---

## 1. Loose Objects (`.git/objects/xx/yyyy...`)

Every Git object is content-addressed by its SHA-1 digest over:

```text
"<type> <decimal-size>\0<payload>"
```

- Compressed with RFC 1950 zlib (`CMF=0x78, FLG=0x9C` + RFC 1951 DEFLATE stream + 4-byte big-endian Adler-32 trailer).
- Stored under `<objects_dir>/<hex[0..1]>/<hex[2..39]>` via atomic lockfile rename.

---

## 2. Packfiles & Pack Indexes (`.pack` + `.idx` v2)

`src/pack.c` implements full v2 packfile reading:

1. **`.idx` v2 Lookup**:
   - Validates magic `\377tOc` and version `2`.
   - Uses the 256-entry big-endian fanout table to narrow the binary search to `[fanout[oid[0]-1], fanout[oid[0]])`.
   - Resolves 32-bit offsets directly, or follows MSB-flagged indices into the 64-bit large offset table.
2. **`.pack` Entry Decoding**:
   - Reads the variable-length type/size header (`1=commit`, `2=tree`, `3=blob`, `4=tag`, `6=OFS_DELTA`, `7=REF_DELTA`).
   - For `OFS_DELTA`: decodes Git's negative offset varint, recursively reconstructs the base object inside the same packfile, and applies the Git delta instruction stream (COPY & INSERT opcodes).
   - For `REF_DELTA`: resolves the 20-byte base OID via `gp_odb_read()` and applies the delta instruction stream.

---

## 3. Tree Canonical Sorting

Git requires tree entries to be sorted in a specific order verified by `git fsck --full --strict`:
- Entries are compared byte-by-byte as unsigned bytes.
- Any directory entry (`mode == 040000`) is compared **as if it has a virtual trailing `'/'` (`0x2F`)**.
- Example: file `foo-bar` (`'-' = 0x2D`) and file `foo.txt` (`'.' = 0x2E`) both sort **before** directory `foo` (virtual `'/' = 0x2F`).
- In binary tree encoding, leading octal zeros are omitted (`40000`, `100644`, `100755`, `120000`, `160000`).

---

## 4. Binary Index (`DIRC` v2 / v3)

`src/index.c` reads v2 and v3 indices and writes v2 indices:
- 12-byte header: `"DIRC"` + version (`2` or `3`) + entry count.
- Each entry: 62-byte fixed stat/mode/OID/flags header (+ 2-byte extended flags if v3 extended bit is set) + NUL-terminated path + 1..8 NUL bytes aligning the entry length to a multiple of 8 bytes.
- Conflict stages are encoded in bits 12..13 of `flags`:
  - `0` = normal tracked file
  - `1` = common ancestor (base)
  - `2` = ours (`HEAD`)
  - `3` = theirs (merged branch)
- Trailing 20-byte SHA-1 checksum over the entire preceding file content.
