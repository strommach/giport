# Common Types, Errors & OIDs (`common.h`)

Header: `include/gitport/common.h` (included automatically by `gitport/gitport.h` and `dist/gitport.h`).

---

## Version & Linkage Macros

```c
#define GITPORT_VERSION_MAJOR 1
#define GITPORT_VERSION_MINOR 0
#define GITPORT_VERSION_PATCH 0
#define GITPORT_VERSION_STRING "1.0.0"
```

| Macro | Purpose |
| :--- | :--- |
| `GITPORT_IMPLEMENTATION` | Define in **one** `.c`/`.cpp` file before including `dist/gitport.h` to emit the library implementation |
| `GITPORT_STATIC` | Define before including `dist/gitport.h` to give all public API functions `static` linkage |
| `GITPORT_SHARED` | Define when building or linking against the shared library (`libgitport.dylib` / `.so` / `.dll`) |
| `GP_API` | Export/visibility qualifier automatically configured by the macros above |

---

## Error Reporting

```c
GP_API const char *gp_version_string(void);
GP_API const char *gp_last_error(void);
GP_API void        gp_clear_error(void);
GP_API const char *gp_error_name(gp_error_t err);
```

- `gp_version_string()` returns `"1.0.0"`.
- `gp_last_error()` returns a human-readable diagnostic message from the most recent failing call (or `""`).
- `gp_error_name(err)` returns the symbolic name (e.g. `"GP_ERR_DIRTY"`).

---

## Object IDs (`gp_oid`)

```c
#define GP_OID_RAW_SIZE 20
#define GP_OID_HEX_SIZE 41 /* 40 hex chars + NUL */

typedef struct gp_oid {
    uint8_t raw[GP_OID_RAW_SIZE];
} gp_oid;
```

### Functions

```c
GP_API gp_error_t gp_oid_from_hex(gp_oid *out, const char *hex);
GP_API void       gp_oid_to_hex(const gp_oid *oid, char out_hex[GP_OID_HEX_SIZE]);
GP_API int        gp_oid_cmp(const gp_oid *a, const gp_oid *b);
GP_API bool       gp_oid_equal(const gp_oid *a, const gp_oid *b);
GP_API bool       gp_oid_is_zero(const gp_oid *oid);
```

- `gp_oid_from_hex()` parses a 40-character case-insensitive hex SHA-1 string into `out`. Returns `GP_ERR_INVALID_ARG` on invalid characters or wrong length.
- `gp_oid_to_hex()` formats `oid` as a lowercase 40-character NUL-terminated hex string.
- `gp_oid_cmp()` performs lexicographical comparison (`memcmp` semantics).
- `gp_oid_is_zero()` returns `true` if all 20 bytes are `0x00`.
