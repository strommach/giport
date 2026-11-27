#ifndef GITPORT_CONFIG_H
#define GITPORT_CONFIG_H

#include "common.h"

#ifdef __cplusplus
extern "C" {
#endif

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

/**
 * Initialize an empty gp_config structure.
 */
GP_API void gp_config_init(gp_config *cfg);

/**
 * Free all memory owned by a gp_config.
 */
GP_API void gp_config_free(gp_config *cfg);

/**
 * Parse Git INI-style config text into `cfg`.
 */
GP_API gp_error_t gp_config_parse(const char *text, size_t len, gp_config *cfg);

/**
 * Load and parse a Git config file from disk.
 */
GP_API gp_error_t gp_config_load(const char *path, gp_config *cfg);

/**
 * Atomically save `cfg` to `path` in canonical Git INI format.
 */
GP_API gp_error_t gp_config_save(const char *path, const gp_config *cfg);

/**
 * Look up a config value (section and key are case-insensitive; subsection is case-sensitive).
 * Returns the last matching value, or NULL if not found.
 */
GP_API const char *gp_config_get(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key
);

/**
 * Look up a boolean config value ("true"/"yes"/"on"/"1" vs "false"/"no"/"off"/"0").
 */
GP_API bool gp_config_get_bool(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key,
    bool             default_val
);

/**
 * Set (or update) a config entry.
 */
GP_API gp_error_t gp_config_set(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
);

/**
 * Remove a config entry. Returns GP_OK if removed, GP_ERR_NOT_FOUND if absent.
 */
GP_API gp_error_t gp_config_unset(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key
);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_CONFIG_H */
