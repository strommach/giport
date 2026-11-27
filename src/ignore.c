#include "internal/ignore.h"
#include "internal/buf.h"
#include "internal/platform.h"
#include "internal/repo_internal.h"

#include <stdlib.h>
#include <string.h>

GP_INTERNAL void gp_ignore_init(gp_ignore_list *list) {
    if (!list) return;
    list->rules = NULL;
    list->count = 0;
    list->cap = 0;
}

GP_INTERNAL void gp_ignore_free(gp_ignore_list *list) {
    size_t i;
    if (!list) return;
    for (i = 0; i < list->count; i++) {
        free(list->rules[i].pattern);
    }
    free(list->rules);
    list->rules = NULL;
    list->count = 0;
    list->cap = 0;
}

/* Glob matcher supporting *, ?, **, and [abc] character classes */
static bool gp_glob_match(const char *pat, const char *str) {
    while (*pat) {
        if (pat[0] == '*' && pat[1] == '*') {
            while (pat[0] == '*') pat++;
            if (*pat == '/') pat++;
            if (*pat == '\0') return true;
            while (*str) {
                if (gp_glob_match(pat, str)) return true;
                str++;
            }
            return gp_glob_match(pat, str);
        }
        if (*pat == '*') {
            pat++;
            while (*str && *str != '/') {
                if (gp_glob_match(pat, str)) return true;
                str++;
            }
            return gp_glob_match(pat, str);
        }
        if (*pat == '?') {
            if (*str == '\0' || *str == '/') return false;
            pat++;
            str++;
            continue;
        }
        if (*pat == '[') {
            const char *p = pat + 1;
            bool invert = false;
            bool matched = false;
            if (*str == '\0' || *str == '/') return false;
            if (*p == '!' || *p == '^') {
                invert = true;
                p++;
            }
            while (*p && *p != ']') {
                if (p[1] == '-' && p[2] && p[2] != ']') {
                    if ((unsigned char)*str >= (unsigned char)p[0] &&
                        (unsigned char)*str <= (unsigned char)p[2]) {
                        matched = true;
                    }
                    p += 3;
                } else {
                    if (*str == *p) matched = true;
                    p++;
                }
            }
            if (*p != ']') return false;
            if (invert) matched = !matched;
            if (!matched) return false;
            pat = p + 1;
            str++;
            continue;
        }
        if (*pat == '\\' && pat[1] != '\0') {
            pat++;
        }
        if (*pat != *str) return false;
        pat++;
        str++;
    }
    return *str == '\0';
}

GP_INTERNAL gp_error_t gp_ignore_add_text(gp_ignore_list *list, const char *text, size_t len) {
    const char *p = text;
    const char *end = text + len;

    if (!list || (len > 0 && !text)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ignore_add_text arguments");
    }

    while (p < end) {
        const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
        const char *line_end = nl ? nl : end;
        const char *s = p;
        size_t rlen;
        bool negated = false;
        bool dir_only = false;
        bool anchored = false;
        char *pat;

        if (line_end > s && *(line_end - 1) == '\r') line_end--;
        while (line_end > s && *(line_end - 1) == ' ') {
            if (line_end - 2 >= s && *(line_end - 2) == '\\') break;
            line_end--;
        }

        if (s == line_end || *s == '#') {
            p = nl ? nl + 1 : end;
            continue;
        }

        if (*s == '!') {
            negated = true;
            s++;
        }
        if (s < line_end && *s == '\\' && (s[1] == '#' || s[1] == '!')) {
            s++;
        }
        if (line_end > s && *(line_end - 1) == '/') {
            dir_only = true;
            line_end--;
        }
        if (s < line_end && *s == '/') {
            anchored = true;
            s++;
        }

        rlen = (size_t)(line_end - s);
        if (rlen == 0) {
            p = nl ? nl + 1 : end;
            continue;
        }

        /* Any pattern containing an internal '/' is anchored to repo root */
        if (!anchored && memchr(s, '/', rlen) != NULL) {
            anchored = true;
        }

        if (list->count == list->cap) {
            size_t new_cap = list->cap ? list->cap * 2 : 16;
            gp_ignore_rule *tmp = (gp_ignore_rule *)realloc(list->rules, new_cap * sizeof(gp_ignore_rule));
            if (!tmp) return gp_set_error(GP_ERR_NOMEM, "out of memory growing ignore rules");
            list->rules = tmp;
            list->cap = new_cap;
        }

        pat = (char *)malloc(rlen + 1);
        if (!pat) return gp_set_error(GP_ERR_NOMEM, "out of memory copying ignore pattern");
        memcpy(pat, s, rlen);
        pat[rlen] = '\0';

        list->rules[list->count].pattern = pat;
        list->rules[list->count].negated = negated;
        list->rules[list->count].dir_only = dir_only;
        list->rules[list->count].anchored = anchored;
        list->count++;

        p = nl ? nl + 1 : end;
    }

    return GP_OK;
}

GP_INTERNAL gp_error_t gp_ignore_load_repo(const gp_repo *repo, gp_ignore_list *list) {
    gp_buf path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (!repo || !list) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid ignore_load_repo arguments");
    }

    /* 1. .git/info/exclude */
    err = gp_path_join(&path, repo->git_dir, "info/exclude");
    if (err == GP_OK && gp_fs_is_file(path.data)) {
        if (gp_fs_read_file(path.data, &content) == GP_OK) {
            err = gp_ignore_add_text(list, content.data, content.len);
        }
    }
    if (err != GP_OK) goto cleanup;

    /* 2. <workdir>/.gitignore */
    if (repo->workdir) {
        err = gp_path_join(&path, repo->workdir, ".gitignore");
        if (err == GP_OK && gp_fs_is_file(path.data)) {
            if (gp_fs_read_file(path.data, &content) == GP_OK) {
                err = gp_ignore_add_text(list, content.data, content.len);
            }
        }
    }

cleanup:
    gp_buf_free(&path);
    gp_buf_free(&content);
    return err;
}

static bool gp_ignore_rule_matches_path(const gp_ignore_rule *r, const char *rel_path, bool is_dir) {
    if (r->dir_only && !is_dir) {
        return false;
    }
    if (r->anchored) {
        return gp_glob_match(r->pattern, rel_path);
    }
    /* Match against basename OR full path */
    if (gp_glob_match(r->pattern, gp_path_basename(rel_path))) {
        return true;
    }
    return gp_glob_match(r->pattern, rel_path);
}

GP_INTERNAL bool gp_ignore_match(const gp_ignore_list *list, const char *rel_path, bool is_dir) {
    bool ignored = false;
    size_t i;

    if (!rel_path || rel_path[0] == '\0') return false;
    if (strcmp(rel_path, ".git") == 0 || strncmp(rel_path, ".git/", 5) == 0) {
        return true;
    }
    if (!list || list->count == 0) return false;

    /* Also check if any parent directory is ignored */
    {
        const char *slash = strchr(rel_path, '/');
        while (slash) {
            gp_buf parent = GP_BUF_INIT;
            if (gp_buf_put(&parent, rel_path, (size_t)(slash - rel_path)) == GP_OK) {
                if (gp_ignore_match(list, parent.data, true)) {
                    gp_buf_free(&parent);
                    return true;
                }
            }
            gp_buf_free(&parent);
            slash = strchr(slash + 1, '/');
        }
    }

    for (i = 0; i < list->count; i++) {
        if (gp_ignore_rule_matches_path(&list->rules[i], rel_path, is_dir)) {
            ignored = !list->rules[i].negated;
        }
    }
    return ignored;
}
