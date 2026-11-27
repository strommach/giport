#include "internal/buf.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GP_INTERNAL void gp_buf_init(gp_buf *buf) {
    if (!buf) return;
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

GP_INTERNAL void gp_buf_free(gp_buf *buf) {
    if (!buf) return;
    free(buf->data);
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
}

GP_INTERNAL void gp_buf_clear(gp_buf *buf) {
    if (!buf) return;
    buf->len = 0;
    if (buf->data) {
        buf->data[0] = '\0';
    }
}

GP_INTERNAL gp_error_t gp_buf_reserve(gp_buf *buf, size_t additional) {
    size_t needed;
    size_t new_cap;
    char *new_data;

    if (!buf) return gp_set_error(GP_ERR_INVALID_ARG, "buf is NULL");
    if (additional > ((size_t)-1) - buf->len - 1) {
        return gp_set_error(GP_ERR_NOMEM, "buffer size overflow");
    }
    needed = buf->len + additional + 1;
    if (needed <= buf->cap) {
        return GP_OK;
    }

    new_cap = buf->cap ? buf->cap : 64;
    while (new_cap < needed) {
        if (new_cap > ((size_t)-1) / 2) {
            new_cap = needed;
            break;
        }
        new_cap *= 2;
    }

    new_data = (char *)realloc(buf->data, new_cap);
    if (!new_data) {
        return gp_set_error(GP_ERR_NOMEM, "out of memory allocating %zu bytes", new_cap);
    }

    buf->data = new_data;
    buf->cap = new_cap;
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_buf_put(gp_buf *buf, const void *data, size_t len) {
    gp_error_t err;
    if (!buf) return gp_set_error(GP_ERR_INVALID_ARG, "buf is NULL");
    if (len == 0) {
        if (!buf->data) {
            err = gp_buf_reserve(buf, 0);
            if (err != GP_OK) return err;
            buf->data[0] = '\0';
        }
        return GP_OK;
    }
    if (!data) return gp_set_error(GP_ERR_INVALID_ARG, "data is NULL");

    err = gp_buf_reserve(buf, len);
    if (err != GP_OK) return err;

    memcpy(buf->data + buf->len, data, len);
    buf->len += len;
    buf->data[buf->len] = '\0';
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_buf_puts(gp_buf *buf, const char *str) {
    if (!str) return gp_set_error(GP_ERR_INVALID_ARG, "str is NULL");
    return gp_buf_put(buf, str, strlen(str));
}

GP_INTERNAL gp_error_t gp_buf_putc(gp_buf *buf, char c) {
    return gp_buf_put(buf, &c, 1);
}

GP_INTERNAL gp_error_t gp_buf_printf(gp_buf *buf, const char *fmt, ...) {
    va_list args, args_copy;
    int needed;
    gp_error_t err;

    if (!buf || !fmt) return gp_set_error(GP_ERR_INVALID_ARG, "invalid printf args");

    va_start(args, fmt);
    va_copy(args_copy, args);
    needed = vsnprintf(NULL, 0, fmt, args);
    va_end(args);

    if (needed < 0) {
        va_end(args_copy);
        return gp_set_error(GP_ERR_GENERIC, "vsnprintf formatting error");
    }

    err = gp_buf_reserve(buf, (size_t)needed);
    if (err != GP_OK) {
        va_end(args_copy);
        return err;
    }

    vsnprintf(buf->data + buf->len, (size_t)needed + 1, fmt, args_copy);
    va_end(args_copy);
    buf->len += (size_t)needed;
    return GP_OK;
}

GP_INTERNAL char *gp_buf_detach(gp_buf *buf, size_t *out_len) {
    char *ptr;
    if (!buf) return NULL;
    if (!buf->data) {
        if (gp_buf_reserve(buf, 0) != GP_OK) return NULL;
        buf->data[0] = '\0';
    }
    ptr = buf->data;
    if (out_len) *out_len = buf->len;
    buf->data = NULL;
    buf->len = 0;
    buf->cap = 0;
    return ptr;
}

static int gp_is_sep(char c) {
    return c == '/' || c == '\\';
}

GP_INTERNAL gp_error_t gp_path_join(gp_buf *out, const char *a, const char *b) {
    gp_error_t err;
    size_t alen;

    if (!out || !a || !b) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid path_join arguments");
    }

    gp_buf_clear(out);
    alen = strlen(a);

    if (alen == 0) {
        return gp_buf_puts(out, b);
    }

    while (alen > 1 && gp_is_sep(a[alen - 1])) {
        alen--;
    }

    err = gp_buf_put(out, a, alen);
    if (err != GP_OK) return err;

    while (*b && gp_is_sep(*b)) {
        b++;
    }

    if (*b) {
        if (!gp_is_sep(out->data[out->len - 1])) {
            err = gp_buf_putc(out, '/');
            if (err != GP_OK) return err;
        }
        err = gp_buf_puts(out, b);
        if (err != GP_OK) return err;
    }

    return GP_OK;
}

GP_INTERNAL gp_error_t gp_path_normalize(gp_buf *out, const char *path) {
    const char *p;
    int is_abs = 0;
    size_t *seg_starts = NULL;
    size_t seg_count = 0;
    size_t seg_cap = 0;
    gp_error_t err = GP_OK;

    if (!out || !path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid path_normalize arguments");
    }

    gp_buf_clear(out);
    if (path[0] == '\0') {
        return gp_buf_puts(out, ".");
    }

    p = path;
    if (gp_is_sep(*p)) {
        is_abs = 1;
        while (gp_is_sep(*p)) p++;
    }

    if (is_abs) {
        err = gp_buf_putc(out, '/');
        if (err != GP_OK) return err;
    }

    while (*p) {
        const char *start = p;
        size_t len;

        while (*p && !gp_is_sep(*p)) p++;
        len = (size_t)(p - start);
        while (*p && gp_is_sep(*p)) p++;

        if (len == 0 || (len == 1 && start[0] == '.')) {
            continue;
        }

        if (len == 2 && start[0] == '.' && start[1] == '.') {
            if (seg_count > 0) {
                size_t prev_start = seg_starts[seg_count - 1];
                size_t prev_len = out->len - prev_start;
                if (!(prev_len == 2 && out->data[prev_start] == '.' && out->data[prev_start + 1] == '.')) {
                    seg_count--;
                    if (prev_start > (size_t)(is_abs ? 1 : 0)) {
                        out->len = prev_start - 1; /* remove preceding '/' */
                    } else {
                        out->len = prev_start;
                    }
                    out->data[out->len] = '\0';
                    continue;
                }
            } else if (is_abs) {
                continue; /* cannot go above root */
            }
        }

        if (seg_count == seg_cap) {
            size_t new_cap = seg_cap ? seg_cap * 2 : 16;
            size_t *tmp = (size_t *)realloc(seg_starts, new_cap * sizeof(size_t));
            if (!tmp) {
                free(seg_starts);
                return gp_set_error(GP_ERR_NOMEM, "out of memory normalizing path");
            }
            seg_starts = tmp;
            seg_cap = new_cap;
        }

        if (out->len > 0 && out->data[out->len - 1] != '/') {
            err = gp_buf_putc(out, '/');
            if (err != GP_OK) {
                free(seg_starts);
                return err;
            }
        }

        seg_starts[seg_count++] = out->len;
        err = gp_buf_put(out, start, len);
        if (err != GP_OK) {
            free(seg_starts);
            return err;
        }
    }

    free(seg_starts);

    if (out->len == 0) {
        return gp_buf_puts(out, ".");
    }
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_path_dirname(gp_buf *out, const char *path) {
    size_t len;

    if (!out || !path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid path_dirname arguments");
    }

    gp_buf_clear(out);
    len = strlen(path);
    while (len > 1 && gp_is_sep(path[len - 1])) {
        len--;
    }
    while (len > 0 && !gp_is_sep(path[len - 1])) {
        len--;
    }
    if (len == 0) {
        return gp_buf_puts(out, ".");
    }
    while (len > 1 && gp_is_sep(path[len - 1])) {
        len--;
    }
    return gp_buf_put(out, path, len);
}

GP_INTERNAL const char *gp_path_basename(const char *path) {
    const char *last = path;
    if (!path) return "";
    for (const char *p = path; *p; p++) {
        if (gp_is_sep(*p) && *(p + 1) != '\0') {
            last = p + 1;
        }
    }
    return last;
}
