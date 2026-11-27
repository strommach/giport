#include "gitport/config.h"
#include "internal/buf.h"
#include "internal/platform.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static char *gp_cfg_strdup(const char *s) {
    size_t n;
    char *copy;
    if (!s) return NULL;
    n = strlen(s);
    copy = (char *)malloc(n + 1);
    if (!copy) return NULL;
    memcpy(copy, s, n + 1);
    return copy;
}

static char *gp_cfg_strdup_lower(const char *s, size_t n) {
    char *copy = (char *)malloc(n + 1);
    size_t i;
    if (!copy) return NULL;
    for (i = 0; i < n; i++) {
        copy[i] = (char)tolower((unsigned char)s[i]);
    }
    copy[n] = '\0';
    return copy;
}

static int gp_strcasecmp_local(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

static bool gp_cfg_entry_matches(
    const gp_config_entry *e,
    const char *section,
    const char *subsection,
    const char *key
) {
    if (gp_strcasecmp_local(e->section, section) != 0) return false;
    if (gp_strcasecmp_local(e->key, key) != 0) return false;
    if (!e->subsection && !subsection) return true;
    if (!e->subsection || !subsection) return false;
    return strcmp(e->subsection, subsection) == 0;
}

GP_API void gp_config_init(gp_config *cfg) {
    if (!cfg) return;
    cfg->entries = NULL;
    cfg->count = 0;
    cfg->cap = 0;
}

GP_API void gp_config_free(gp_config *cfg) {
    size_t i;
    if (!cfg) return;
    for (i = 0; i < cfg->count; i++) {
        free(cfg->entries[i].section);
        free(cfg->entries[i].subsection);
        free(cfg->entries[i].key);
        free(cfg->entries[i].value);
    }
    free(cfg->entries);
    cfg->entries = NULL;
    cfg->count = 0;
    cfg->cap = 0;
}

static gp_error_t gp_cfg_append_raw(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
) {
    gp_config_entry *e;
    if (cfg->count == cfg->cap) {
        size_t new_cap = cfg->cap ? cfg->cap * 2 : 16;
        gp_config_entry *tmp = (gp_config_entry *)realloc(cfg->entries, new_cap * sizeof(gp_config_entry));
        if (!tmp) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory growing config");
        }
        cfg->entries = tmp;
        cfg->cap = new_cap;
    }

    e = &cfg->entries[cfg->count];
    e->section = gp_cfg_strdup_lower(section, strlen(section));
    e->subsection = subsection ? gp_cfg_strdup(subsection) : NULL;
    e->key = gp_cfg_strdup_lower(key, strlen(key));
    e->value = gp_cfg_strdup(value ? value : "");

    if (!e->section || (subsection && !e->subsection) || !e->key || !e->value) {
        free(e->section);
        free(e->subsection);
        free(e->key);
        free(e->value);
        return gp_set_error(GP_ERR_NOMEM, "out of memory copying config entry");
    }

    cfg->count++;
    return GP_OK;
}

GP_API gp_error_t gp_config_parse(const char *text, size_t len, gp_config *cfg) {
    const char *p = text;
    const char *end = text + len;
    char *cur_section = NULL;
    char *cur_subsection = NULL;
    gp_error_t err = GP_OK;

    if (!cfg || (len > 0 && !text)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_parse arguments");
    }

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        const char *line_end = nl ? nl : end;
        const char *s = p;

        if (line_end > s && *(line_end - 1) == '\r') {
            line_end--;
        }
        while (s < line_end && (*s == ' ' || *s == '\t')) s++;

        if (s == line_end || *s == '#' || *s == ';') {
            p = nl ? nl + 1 : end;
            continue;
        }

        if (*s == '[') {
            /* Section header: [section] or [section "subsection"] */
            const char *close = (const char *)memchr(s + 1, ']', (size_t)(line_end - (s + 1)));
            const char *sec_start = s + 1;
            const char *sec_end;
            const char *quote;

            if (!close) {
                err = gp_set_error(GP_ERR_CORRUPT, "unterminated config section header");
                goto cleanup;
            }

            free(cur_section);
            free(cur_subsection);
            cur_section = NULL;
            cur_subsection = NULL;

            quote = (const char *)memchr(sec_start, '"', (size_t)(close - sec_start));
            if (quote) {
                gp_buf sub = GP_BUF_INIT;
                const char *q = quote + 1;
                sec_end = quote;
                while (sec_end > sec_start && (sec_end[-1] == ' ' || sec_end[-1] == '\t')) {
                    sec_end--;
                }
                while (q < close && *q != '"') {
                    if (*q == '\\' && q + 1 < close) {
                        q++;
                    }
                    err = gp_buf_putc(&sub, *q++);
                    if (err != GP_OK) {
                        gp_buf_free(&sub);
                        goto cleanup;
                    }
                }
                cur_subsection = gp_buf_detach(&sub, NULL);
            } else {
                sec_end = close;
                while (sec_end > sec_start && (sec_end[-1] == ' ' || sec_end[-1] == '\t')) {
                    sec_end--;
                }
            }

            cur_section = gp_cfg_strdup_lower(sec_start, (size_t)(sec_end - sec_start));
            if (!cur_section) {
                err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing section");
                goto cleanup;
            }
        } else if (cur_section) {
            /* key = value  OR  boolean key without '=' */
            const char *eq = (const char *)memchr(s, '=', (size_t)(line_end - s));
            const char *key_end;
            char *key = NULL;
            gp_buf val = GP_BUF_INIT;

            if (eq) {
                const char *v = eq + 1;
                bool in_quotes = false;
                key_end = eq;
                while (key_end > s && (key_end[-1] == ' ' || key_end[-1] == '\t')) {
                    key_end--;
                }
                key = gp_cfg_strdup_lower(s, (size_t)(key_end - s));
                if (!key) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing key");
                    goto cleanup;
                }

                while (v < line_end && (*v == ' ' || *v == '\t')) v++;
                while (v < line_end) {
                    if (!in_quotes && (*v == '#' || *v == ';')) {
                        break;
                    }
                    if (*v == '"') {
                        in_quotes = !in_quotes;
                        v++;
                        continue;
                    }
                    if (*v == '\\' && v + 1 < line_end) {
                        v++;
                        switch (*v) {
                            case 'n':  err = gp_buf_putc(&val, '\n'); break;
                            case 't':  err = gp_buf_putc(&val, '\t'); break;
                            case 'b':  err = gp_buf_putc(&val, '\b'); break;
                            default:   err = gp_buf_putc(&val, *v);   break;
                        }
                        if (err != GP_OK) { free(key); gp_buf_free(&val); goto cleanup; }
                        v++;
                        continue;
                    }
                    err = gp_buf_putc(&val, *v++);
                    if (err != GP_OK) { free(key); gp_buf_free(&val); goto cleanup; }
                }

                /* Trim trailing unquoted whitespace */
                while (val.len > 0 && (val.data[val.len - 1] == ' ' || val.data[val.len - 1] == '\t')) {
                    val.data[--val.len] = '\0';
                }

                err = gp_cfg_append_raw(cfg, cur_section, cur_subsection, key, val.data ? val.data : "");
                free(key);
                gp_buf_free(&val);
                if (err != GP_OK) goto cleanup;
            } else {
                /* Implicit boolean true */
                key_end = line_end;
                while (key_end > s && (key_end[-1] == ' ' || key_end[-1] == '\t')) {
                    key_end--;
                }
                key = gp_cfg_strdup_lower(s, (size_t)(key_end - s));
                if (!key) {
                    err = gp_set_error(GP_ERR_NOMEM, "out of memory parsing boolean key");
                    goto cleanup;
                }
                err = gp_cfg_append_raw(cfg, cur_section, cur_subsection, key, "true");
                free(key);
                if (err != GP_OK) goto cleanup;
            }
        }

        p = nl ? nl + 1 : end;
    }

cleanup:
    free(cur_section);
    free(cur_subsection);
    return err;
}

GP_API gp_error_t gp_config_load(const char *path, gp_config *cfg) {
    gp_buf raw = GP_BUF_INIT;
    gp_error_t err;

    if (!path || !cfg) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_load arguments");
    }

    gp_config_init(cfg);
    err = gp_fs_read_file(path, &raw);
    if (err != GP_OK) {
        gp_buf_free(&raw);
        return err;
    }

    err = gp_config_parse(raw.data, raw.len, cfg);
    gp_buf_free(&raw);
    if (err != GP_OK) {
        gp_config_free(cfg);
    }
    return err;
}

GP_API gp_error_t gp_config_save(const char *path, const gp_config *cfg) {
    gp_buf out = GP_BUF_INIT;
    gp_lockfile lock = GP_LOCKFILE_INIT;
    bool *written = NULL;
    size_t i, j;
    gp_error_t err = GP_OK;

    if (!path || !cfg) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_save arguments");
    }

    if (cfg->count > 0) {
        written = (bool *)calloc(cfg->count, sizeof(bool));
        if (!written) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory saving config");
        }
    }

    for (i = 0; i < cfg->count; i++) {
        const gp_config_entry *sec = &cfg->entries[i];
        if (written[i]) continue;

        if (sec->subsection) {
            err = gp_buf_printf(&out, "[%s \"%s\"]\n", sec->section, sec->subsection);
        } else {
            err = gp_buf_printf(&out, "[%s]\n", sec->section);
        }
        if (err != GP_OK) goto cleanup;

        for (j = i; j < cfg->count; j++) {
            const gp_config_entry *e = &cfg->entries[j];
            if (written[j]) continue;
            if (strcmp(e->section, sec->section) != 0) continue;
            if ((e->subsection == NULL) != (sec->subsection == NULL)) continue;
            if (e->subsection && strcmp(e->subsection, sec->subsection) != 0) continue;

            err = gp_buf_printf(&out, "\t%s = %s\n", e->key, e->value);
            if (err != GP_OK) goto cleanup;
            written[j] = true;
        }
    }

    err = gp_lockfile_acquire(&lock, path);
    if (err != GP_OK) goto cleanup;
    err = gp_lockfile_write(&lock, out.data ? out.data : "", out.len);
    if (err != GP_OK) {
        gp_lockfile_rollback(&lock);
        goto cleanup;
    }
    err = gp_lockfile_commit(&lock);

cleanup:
    free(written);
    gp_buf_free(&out);
    return err;
}

GP_API const char *gp_config_get(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key
) {
    const char *result = NULL;
    size_t i;
    if (!cfg || !section || !key) return NULL;
    for (i = 0; i < cfg->count; i++) {
        if (gp_cfg_entry_matches(&cfg->entries[i], section, subsection, key)) {
            result = cfg->entries[i].value;
        }
    }
    return result;
}

GP_API bool gp_config_get_bool(
    const gp_config *cfg,
    const char      *section,
    const char      *subsection,
    const char      *key,
    bool             default_val
) {
    const char *val = gp_config_get(cfg, section, subsection, key);
    if (!val) return default_val;
    if (gp_strcasecmp_local(val, "true") == 0 ||
        gp_strcasecmp_local(val, "yes") == 0 ||
        gp_strcasecmp_local(val, "on") == 0 ||
        strcmp(val, "1") == 0) {
        return true;
    }
    if (gp_strcasecmp_local(val, "false") == 0 ||
        gp_strcasecmp_local(val, "no") == 0 ||
        gp_strcasecmp_local(val, "off") == 0 ||
        strcmp(val, "0") == 0) {
        return false;
    }
    return default_val;
}

GP_API gp_error_t gp_config_set(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key,
    const char *value
) {
    size_t i;
    if (!cfg || !section || !key || !value) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_set arguments");
    }

    for (i = 0; i < cfg->count; i++) {
        if (gp_cfg_entry_matches(&cfg->entries[i], section, subsection, key)) {
            char *copy = gp_cfg_strdup(value);
            if (!copy) return gp_set_error(GP_ERR_NOMEM, "out of memory updating config value");
            free(cfg->entries[i].value);
            cfg->entries[i].value = copy;
            return GP_OK;
        }
    }

    return gp_cfg_append_raw(cfg, section, subsection, key, value);
}

GP_API gp_error_t gp_config_unset(
    gp_config  *cfg,
    const char *section,
    const char *subsection,
    const char *key
) {
    size_t i;
    bool removed = false;
    if (!cfg || !section || !key) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid config_unset arguments");
    }

    for (i = 0; i < cfg->count; ) {
        if (gp_cfg_entry_matches(&cfg->entries[i], section, subsection, key)) {
            free(cfg->entries[i].section);
            free(cfg->entries[i].subsection);
            free(cfg->entries[i].key);
            free(cfg->entries[i].value);
            if (i + 1 < cfg->count) {
                memmove(&cfg->entries[i], &cfg->entries[i + 1],
                        (cfg->count - i - 1) * sizeof(gp_config_entry));
            }
            cfg->count--;
            removed = true;
        } else {
            i++;
        }
    }
    return removed ? GP_OK : GP_ERR_NOT_FOUND;
}
