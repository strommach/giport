# Configuration (`config.h`)

Header: `include/gitport/config.h`

Parses, queries, mutates, and atomically saves Git INI configuration files (`.git/config`).

---

## Types

```c
typedef struct gp_config_entry {
    char *section;
    char *subsection; /* NULL if no subsection */
    char *key;
    char *value;
} gp_config_entry;

typedef struct gp_config {
    gp_config_entry *entries;
    size_t           count;
    size_t           cap;
} gp_config;
```

---

## Functions

```c
GP_API void        gp_config_init(gp_config *cfg);
GP_API void        gp_config_free(gp_config *cfg);
GP_API gp_error_t  gp_config_parse(const char *text, size_t len, gp_config *cfg);
GP_API gp_error_t  gp_config_load(const char *path, gp_config *cfg);
GP_API gp_error_t  gp_config_save(const char *path, const gp_config *cfg);

GP_API const char *gp_config_get(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key
);

GP_API bool gp_config_get_bool(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key,
    bool             default_val
);

GP_API gp_error_t gp_config_set(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
);

GP_API gp_error_t gp_config_unset(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key
);
```

### Matching Rules (Git-Compatible)
- **`section`** and **`key`** are matched **case-insensitively**.
- **`subsection`** (e.g. `[remote "origin"]`) is matched **case-sensitively**.
- `gp_config_get_bool()` recognizes `true`/`yes`/`on`/`1` and `false`/`no`/`off`/`0` (case-insensitive), as well as implicit boolean keys without `=`.
- `gp_config_save()` writes grouped sections atomically via `.lock`.
