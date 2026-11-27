#ifndef GITPORT_INTERNAL_BUF_H
#define GITPORT_INTERNAL_BUF_H

#include "internal/common_internal.h"
#include <stddef.h>

/**
 * Growable NUL-terminated byte buffer (safe for both binary data and C strings).
 */
typedef struct gp_buf {
    char  *data;
    size_t len;
    size_t cap;
} gp_buf;

#define GP_BUF_INIT { NULL, 0, 0 }

GP_INTERNAL void       gp_buf_init(gp_buf *buf);
GP_INTERNAL void       gp_buf_free(gp_buf *buf);
GP_INTERNAL void       gp_buf_clear(gp_buf *buf);
GP_INTERNAL gp_error_t gp_buf_reserve(gp_buf *buf, size_t additional);
GP_INTERNAL gp_error_t gp_buf_put(gp_buf *buf, const void *data, size_t len);
GP_INTERNAL gp_error_t gp_buf_puts(gp_buf *buf, const char *str);
GP_INTERNAL gp_error_t gp_buf_putc(gp_buf *buf, char c);
GP_INTERNAL gp_error_t gp_buf_printf(gp_buf *buf, const char *fmt, ...);
GP_INTERNAL char      *gp_buf_detach(gp_buf *buf, size_t *out_len);

/* Path helpers */
GP_INTERNAL gp_error_t gp_path_join(gp_buf *out, const char *a, const char *b);
GP_INTERNAL gp_error_t gp_path_normalize(gp_buf *out, const char *path);
GP_INTERNAL gp_error_t gp_path_dirname(gp_buf *out, const char *path);
GP_INTERNAL const char *gp_path_basename(const char *path);

#endif /* GITPORT_INTERNAL_BUF_H */
