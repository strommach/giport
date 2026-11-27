/*
 * gitport.h - Portable zero-dependency C99 Git library (single-header edition)
 *
 * AUTO-GENERATED FILE - DO NOT EDIT DIRECTLY.
 * Regenerate with: python3 tools/amalgamate.py
 *
 * Usage:
 *   In ONE C/C++ translation unit:
 *     #define GITPORT_IMPLEMENTATION
 *     #include "gitport.h"
 *
 *   In all other translation units:
 *     #include "gitport.h"
 *
 *   Optional: #define GITPORT_STATIC before including to make all API symbols static.
 *
 * License: MIT (see LICENSE.txt)
 */

#ifndef GITPORT_SINGLE_HEADER_H
#define GITPORT_SINGLE_HEADER_H

/* --- BEGIN include/gitport/common.h --- */
#ifndef GITPORT_COMMON_H
#define GITPORT_COMMON_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define GITPORT_VERSION_MAJOR 0
#define GITPORT_VERSION_MINOR 1
#define GITPORT_VERSION_PATCH 0
#define GITPORT_VERSION_STRING "0.1.0"

#ifndef GP_MAYBE_UNUSED
#  if defined(__GNUC__) || defined(__clang__)
#    define GP_MAYBE_UNUSED __attribute__((unused))
#  else
#    define GP_MAYBE_UNUSED
#  endif
#endif

#ifndef GP_API
#  if defined(GITPORT_STATIC)
#    define GP_API static GP_MAYBE_UNUSED
#  elif defined(_WIN32) && defined(GITPORT_SHARED)
#    ifdef GITPORT_BUILDING
#      define GP_API __declspec(dllexport)
#    else
#      define GP_API __declspec(dllimport)
#    endif
#  elif (defined(__GNUC__) || defined(__clang__)) && defined(GITPORT_SHARED)
#    define GP_API __attribute__((visibility("default")))
#  else
#    define GP_API extern
#  endif
#endif

/**
 * Error codes returned by gitport functions.
 * GP_OK (0) indicates success; all errors are negative.
 */
typedef enum gp_error_t {
    GP_OK              =  0,
    GP_ERR_GENERIC     = -1,
    GP_ERR_INVALID_ARG = -2,
    GP_ERR_NOMEM       = -3,
    GP_ERR_IO          = -4,
    GP_ERR_NOT_FOUND   = -5,
    GP_ERR_EXISTS      = -6,
    GP_ERR_NOT_A_REPO  = -7,
    GP_ERR_CORRUPT     = -8,
    GP_ERR_ZLIB        = -9,
    GP_ERR_LOCKED      = -10,
    GP_ERR_DIRTY       = -11,
    GP_ERR_CONFLICT    = -12,
    GP_ERR_AMBIGUOUS   = -13,
    GP_ERR_UNSUPPORTED = -14
} gp_error_t;

#define GP_OID_RAW_SIZE 20
#define GP_OID_HEX_SIZE 41 /* 40 hex chars + NUL */

/**
 * 20-byte SHA-1 Git Object ID.
 */
typedef struct gp_oid {
    uint8_t raw[GP_OID_RAW_SIZE];
} gp_oid;

/**
 * Parse a 40-character hexadecimal SHA-1 string into a gp_oid.
 */
GP_API gp_error_t gp_oid_from_hex(gp_oid *out, const char *hex);

/**
 * Format a gp_oid as a NUL-terminated 40-character lowercase hex string.
 * `out_hex` must be at least GP_OID_HEX_SIZE (41) bytes.
 */
GP_API void gp_oid_to_hex(const gp_oid *oid, char out_hex[GP_OID_HEX_SIZE]);

/**
 * Lexicographically compare two OIDs (memcmp semantics).
 */
GP_API int gp_oid_cmp(const gp_oid *a, const gp_oid *b);

/**
 * Return true if two OIDs are identical.
 */
GP_API bool gp_oid_equal(const gp_oid *a, const gp_oid *b);

/**
 * Return true if all 20 bytes of the OID are zero.
 */
GP_API bool gp_oid_is_zero(const gp_oid *oid);

/**
 * Return the gitport library version string (e.g. "0.1.0").
 */
GP_API const char *gp_version_string(void);

/**
 * Return a human-readable description of the most recent error,
 * or an empty string if no error is recorded.
 */
GP_API const char *gp_last_error(void);

/**
 * Clear the last recorded error message.
 */
GP_API void gp_clear_error(void);

/**
 * Return a short static name for an error code.
 */
GP_API const char *gp_error_name(gp_error_t err);

#ifdef __cplusplus
}
#endif

#endif /* GITPORT_COMMON_H */
/* --- END include/gitport/common.h --- */

#endif /* GITPORT_SINGLE_HEADER_H */

#ifdef GITPORT_IMPLEMENTATION
#ifndef GITPORT_IMPLEMENTATION_INCLUDED
#define GITPORT_IMPLEMENTATION_INCLUDED

#ifndef GITPORT_AMALGAMATED
#define GITPORT_AMALGAMATED 1
#endif

/* --- BEGIN src/internal/common_internal.h --- */
#ifndef GITPORT_INTERNAL_COMMON_H
#define GITPORT_INTERNAL_COMMON_H


#ifndef GP_INTERNAL
#  ifdef GITPORT_AMALGAMATED
#    define GP_INTERNAL static GP_MAYBE_UNUSED
#  elif defined(__GNUC__) || defined(__clang__)
#    define GP_INTERNAL __attribute__((visibility("hidden"))) extern
#  else
#    define GP_INTERNAL extern
#  endif
#endif

#ifndef GP_UNUSED
#  define GP_UNUSED(x) ((void)(x))
#endif

/**
 * Record a formatted error message for retrieval via gp_last_error().
 * Always returns `err` for convenient `return gp_set_error(GP_ERR_IO, ...);` usage.
 */
GP_INTERNAL gp_error_t gp_set_error(gp_error_t err, const char *fmt, ...);

#endif /* GITPORT_INTERNAL_COMMON_H */
/* --- END src/internal/common_internal.h --- */

/* --- BEGIN src/internal/buf.h --- */
#ifndef GITPORT_INTERNAL_BUF_H
#define GITPORT_INTERNAL_BUF_H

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
/* --- END src/internal/buf.h --- */

/* --- BEGIN src/internal/platform.h --- */
#ifndef GITPORT_INTERNAL_PLATFORM_H
#define GITPORT_INTERNAL_PLATFORM_H

#include <stdint.h>
#include <stdbool.h>

typedef struct gp_stat_info {
    uint64_t size;
    int64_t  ctime_sec;
    uint32_t ctime_nsec;
    int64_t  mtime_sec;
    uint32_t mtime_nsec;
    uint32_t dev;
    uint32_t ino;
    uint32_t uid;
    uint32_t gid;
    uint32_t mode;
    bool     is_dir;
    bool     is_file;
    bool     is_symlink;
    bool     is_exec;
} gp_stat_info;

typedef gp_error_t (*gp_dir_cb)(const char *name, bool is_dir, void *payload);

typedef struct gp_lockfile {
    gp_buf target_path;
    gp_buf lock_path;
    int    fd;
    void  *win_handle;
    bool   active;
} gp_lockfile;

#define GP_LOCKFILE_INIT { GP_BUF_INIT, GP_BUF_INIT, -1, NULL, false }

GP_INTERNAL gp_error_t gp_fs_stat(const char *path, gp_stat_info *out);
GP_INTERNAL bool       gp_fs_exists(const char *path);
GP_INTERNAL bool       gp_fs_is_dir(const char *path);
GP_INTERNAL bool       gp_fs_is_file(const char *path);

GP_INTERNAL gp_error_t gp_fs_mkdir_p(const char *path);
GP_INTERNAL gp_error_t gp_fs_read_file(const char *path, gp_buf *out);
GP_INTERNAL gp_error_t gp_fs_write_file(const char *path, const void *data, size_t len, uint32_t mode);
GP_INTERNAL gp_error_t gp_fs_remove(const char *path);
GP_INTERNAL gp_error_t gp_fs_rmdir_recursive(const char *path);
GP_INTERNAL gp_error_t gp_fs_rename(const char *old_path, const char *new_path);
GP_INTERNAL gp_error_t gp_fs_listdir(const char *dir_path, gp_dir_cb cb, void *payload);
GP_INTERNAL gp_error_t gp_fs_getcwd(gp_buf *out);
GP_INTERNAL int64_t    gp_time_now_utc(void);

/* Atomic lockfile (.lock -> rename) */
GP_INTERNAL gp_error_t gp_lockfile_acquire(gp_lockfile *lock, const char *target_path);
GP_INTERNAL gp_error_t gp_lockfile_write(gp_lockfile *lock, const void *data, size_t len);
GP_INTERNAL gp_error_t gp_lockfile_commit(gp_lockfile *lock);
GP_INTERNAL void       gp_lockfile_rollback(gp_lockfile *lock);

#endif /* GITPORT_INTERNAL_PLATFORM_H */
/* --- END src/internal/platform.h --- */

/* --- BEGIN src/internal/sha1.h --- */
#ifndef GITPORT_INTERNAL_SHA1_H
#define GITPORT_INTERNAL_SHA1_H

#include <stddef.h>
#include <stdint.h>

typedef struct gp_sha1_ctx {
    uint32_t state[5];
    uint64_t bit_count;
    uint8_t  buffer[64];
    size_t   buf_len;
} gp_sha1_ctx;

GP_INTERNAL void gp_sha1_init(gp_sha1_ctx *ctx);
GP_INTERNAL void gp_sha1_update(gp_sha1_ctx *ctx, const void *data, size_t len);
GP_INTERNAL void gp_sha1_final(gp_sha1_ctx *ctx, uint8_t digest[GP_OID_RAW_SIZE]);
GP_INTERNAL void gp_sha1_compute(const void *data, size_t len, gp_oid *out);

#endif /* GITPORT_INTERNAL_SHA1_H */
/* --- END src/internal/sha1.h --- */

/* --- BEGIN src/internal/zlib.h --- */
#ifndef GITPORT_INTERNAL_ZLIB_H
#define GITPORT_INTERNAL_ZLIB_H

#include <stddef.h>
#include <stdint.h>

/**
 * Compute RFC 1950 Adler-32 checksum.
 */
GP_INTERNAL uint32_t gp_adler32(const void *data, size_t len);

/**
 * Inflate (decompress) an RFC 1950 zlib stream into `out`.
 * If `out_consumed` is non-NULL, stores the exact number of input bytes
 * consumed by the zlib stream (useful for packfiles).
 */
GP_INTERNAL gp_error_t gp_zlib_inflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out,
    size_t     *out_consumed
);

/**
 * Deflate (compress) raw bytes into an RFC 1950 zlib stream in `out`.
 */
GP_INTERNAL gp_error_t gp_zlib_deflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out
);

#endif /* GITPORT_INTERNAL_ZLIB_H */
/* --- END src/internal/zlib.h --- */

/* --- BEGIN src/error.c --- */
#include <stdarg.h>
#include <stdio.h>

#define GP_ERR_BUF_SIZE 512

static char g_gp_last_error[GP_ERR_BUF_SIZE] = "";

GP_API const char *gp_version_string(void) {
    return GITPORT_VERSION_STRING;
}

GP_API const char *gp_last_error(void) {
    return g_gp_last_error;
}

GP_API void gp_clear_error(void) {
    g_gp_last_error[0] = '\0';
}

GP_API const char *gp_error_name(gp_error_t err) {
    switch (err) {
        case GP_OK:              return "GP_OK";
        case GP_ERR_GENERIC:     return "GP_ERR_GENERIC";
        case GP_ERR_INVALID_ARG: return "GP_ERR_INVALID_ARG";
        case GP_ERR_NOMEM:       return "GP_ERR_NOMEM";
        case GP_ERR_IO:          return "GP_ERR_IO";
        case GP_ERR_NOT_FOUND:   return "GP_ERR_NOT_FOUND";
        case GP_ERR_EXISTS:      return "GP_ERR_EXISTS";
        case GP_ERR_NOT_A_REPO:  return "GP_ERR_NOT_A_REPO";
        case GP_ERR_CORRUPT:     return "GP_ERR_CORRUPT";
        case GP_ERR_ZLIB:        return "GP_ERR_ZLIB";
        case GP_ERR_LOCKED:      return "GP_ERR_LOCKED";
        case GP_ERR_DIRTY:       return "GP_ERR_DIRTY";
        case GP_ERR_CONFLICT:    return "GP_ERR_CONFLICT";
        case GP_ERR_AMBIGUOUS:   return "GP_ERR_AMBIGUOUS";
        case GP_ERR_UNSUPPORTED: return "GP_ERR_UNSUPPORTED";
        default:                 return "GP_ERR_UNKNOWN";
    }
}

GP_INTERNAL gp_error_t gp_set_error(gp_error_t err, const char *fmt, ...) {
    va_list args;
    if (!fmt) {
        g_gp_last_error[0] = '\0';
        return err;
    }
    va_start(args, fmt);
    vsnprintf(g_gp_last_error, sizeof(g_gp_last_error), fmt, args);
    va_end(args);
    g_gp_last_error[sizeof(g_gp_last_error) - 1] = '\0';
    return err;
}
/* --- END src/error.c --- */

/* --- BEGIN src/buf.c --- */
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
/* --- END src/buf.c --- */

/* --- BEGIN src/platform.c --- */
#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE) && !defined(__APPLE__)
#  define _POSIX_C_SOURCE 200809L
#endif


#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#  include <direct.h>
#  include <sys/stat.h>
#else
#  include <dirent.h>
#  include <fcntl.h>
#  include <sys/stat.h>
#  include <sys/types.h>
#  include <unistd.h>
#endif

GP_INTERNAL int64_t gp_time_now_utc(void) {
    return (int64_t)time(NULL);
}

GP_INTERNAL gp_error_t gp_fs_stat(const char *path, gp_stat_info *out) {
    if (!path || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid stat arguments");
    }
    memset(out, 0, sizeof(*out));

#ifdef _WIN32
    struct _stat64 st;
    if (_stat64(path, &st) != 0) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "path not found: %s", path);
        }
        return gp_set_error(GP_ERR_IO, "stat failed for %s: %s", path, strerror(errno));
    }
    out->size = (uint64_t)st.st_size;
    out->ctime_sec = (int64_t)st.st_ctime;
    out->mtime_sec = (int64_t)st.st_mtime;
    out->dev = (uint32_t)st.st_dev;
    out->ino = (uint32_t)st.st_ino;
    out->mode = (uint32_t)st.st_mode;
    out->is_dir = (st.st_mode & _S_IFDIR) != 0;
    out->is_file = (st.st_mode & _S_IFREG) != 0;
    out->is_symlink = false;
    out->is_exec = false;
    return GP_OK;
#else
    struct stat st;
    if (lstat(path, &st) != 0) {
        if (errno == ENOENT || errno == ENOTDIR) {
            return gp_set_error(GP_ERR_NOT_FOUND, "path not found: %s", path);
        }
        return gp_set_error(GP_ERR_IO, "lstat failed for %s: %s", path, strerror(errno));
    }
    out->size = (uint64_t)st.st_size;
    out->ctime_sec = (int64_t)st.st_ctime;
    out->mtime_sec = (int64_t)st.st_mtime;
#  if defined(__APPLE__)
    out->ctime_nsec = (uint32_t)st.st_ctimespec.tv_nsec;
    out->mtime_nsec = (uint32_t)st.st_mtimespec.tv_nsec;
#  elif defined(_POSIX_C_SOURCE) && _POSIX_C_SOURCE >= 200809L
    out->ctime_nsec = (uint32_t)st.st_ctim.tv_nsec;
    out->mtime_nsec = (uint32_t)st.st_mtim.tv_nsec;
#  endif
    out->dev = (uint32_t)st.st_dev;
    out->ino = (uint32_t)st.st_ino;
    out->uid = (uint32_t)st.st_uid;
    out->gid = (uint32_t)st.st_gid;
    out->mode = (uint32_t)st.st_mode;
    out->is_dir = S_ISDIR(st.st_mode) != 0;
    out->is_file = S_ISREG(st.st_mode) != 0;
    out->is_symlink = S_ISLNK(st.st_mode) != 0;
    out->is_exec = out->is_file && ((st.st_mode & 0111) != 0);
    return GP_OK;
#endif
}

GP_INTERNAL bool gp_fs_exists(const char *path) {
    gp_stat_info info;
    return gp_fs_stat(path, &info) == GP_OK;
}

GP_INTERNAL bool gp_fs_is_dir(const char *path) {
    gp_stat_info info;
    return gp_fs_stat(path, &info) == GP_OK && info.is_dir;
}

GP_INTERNAL bool gp_fs_is_file(const char *path) {
    gp_stat_info info;
    return gp_fs_stat(path, &info) == GP_OK && info.is_file;
}

static gp_error_t gp_mkdir_single(const char *path) {
#ifdef _WIN32
    if (_mkdir(path) != 0 && errno != EEXIST) {
        return gp_set_error(GP_ERR_IO, "mkdir failed for %s: %s", path, strerror(errno));
    }
#else
    if (mkdir(path, 0755) != 0 && errno != EEXIST) {
        return gp_set_error(GP_ERR_IO, "mkdir failed for %s: %s", path, strerror(errno));
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_mkdir_p(const char *path) {
    gp_buf tmp = GP_BUF_INIT;
    gp_error_t err;
    size_t i;

    if (!path || path[0] == '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "empty directory path");
    }

    if (gp_fs_is_dir(path)) {
        return GP_OK;
    }

    err = gp_buf_puts(&tmp, path);
    if (err != GP_OK) return err;

    /* Strip trailing separators */
    while (tmp.len > 1 && (tmp.data[tmp.len - 1] == '/' || tmp.data[tmp.len - 1] == '\\')) {
        tmp.data[--tmp.len] = '\0';
    }

    for (i = 1; i < tmp.len; i++) {
        if (tmp.data[i] == '/' || tmp.data[i] == '\\') {
            char saved = tmp.data[i];
            tmp.data[i] = '\0';
            if (tmp.len > 0 && !gp_fs_is_dir(tmp.data)) {
                err = gp_mkdir_single(tmp.data);
                if (err != GP_OK) {
                    gp_buf_free(&tmp);
                    return err;
                }
            }
            tmp.data[i] = saved;
        }
    }

    err = gp_mkdir_single(tmp.data);
    gp_buf_free(&tmp);
    return err;
}

GP_INTERNAL gp_error_t gp_fs_read_file(const char *path, gp_buf *out) {
    FILE *fp;
    unsigned char chunk[8192];
    size_t n;
    gp_error_t err;

    if (!path || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid read_file arguments");
    }

    gp_buf_clear(out);
    fp = fopen(path, "rb");
    if (!fp) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "file not found: %s", path);
        }
        return gp_set_error(GP_ERR_IO, "cannot open %s: %s", path, strerror(errno));
    }

    while ((n = fread(chunk, 1, sizeof(chunk), fp)) > 0) {
        err = gp_buf_put(out, chunk, n);
        if (err != GP_OK) {
            fclose(fp);
            return err;
        }
    }

    if (ferror(fp)) {
        fclose(fp);
        return gp_set_error(GP_ERR_IO, "read error on %s", path);
    }

    fclose(fp);
    if (!out->data) {
        err = gp_buf_put(out, "", 0);
        if (err != GP_OK) return err;
    }
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_write_file(const char *path, const void *data, size_t len, uint32_t mode) {
    FILE *fp;
    gp_buf dir = GP_BUF_INIT;
    gp_error_t err;

    if (!path || (len > 0 && !data)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid write_file arguments");
    }

    err = gp_path_dirname(&dir, path);
    if (err != GP_OK) {
        gp_buf_free(&dir);
        return err;
    }
    if (dir.len > 0 && strcmp(dir.data, ".") != 0) {
        err = gp_fs_mkdir_p(dir.data);
        if (err != GP_OK) {
            gp_buf_free(&dir);
            return err;
        }
    }
    gp_buf_free(&dir);

    fp = fopen(path, "wb");
    if (!fp) {
        return gp_set_error(GP_ERR_IO, "cannot open %s for writing: %s", path, strerror(errno));
    }

    if (len > 0 && fwrite(data, 1, len, fp) != len) {
        fclose(fp);
        return gp_set_error(GP_ERR_IO, "write error on %s", path);
    }

    if (fclose(fp) != 0) {
        return gp_set_error(GP_ERR_IO, "close error on %s: %s", path, strerror(errno));
    }

#ifndef _WIN32
    if (mode != 0) {
        chmod(path, (mode_t)(mode & 0777));
    }
#else
    GP_UNUSED(mode);
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_remove(const char *path) {
    if (!path) return gp_set_error(GP_ERR_INVALID_ARG, "path is NULL");
#ifdef _WIN32
    if (gp_fs_is_dir(path)) {
        if (_rmdir(path) != 0) {
            return gp_set_error(GP_ERR_IO, "rmdir failed for %s: %s", path, strerror(errno));
        }
        return GP_OK;
    }
#endif
    if (remove(path) != 0) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "cannot remove %s: not found", path);
        }
        return gp_set_error(GP_ERR_IO, "remove failed for %s: %s", path, strerror(errno));
    }
    return GP_OK;
}

static gp_error_t gp_rmdir_cb(const char *name, bool is_dir, void *payload) {
    const char *parent = (const char *)payload;
    gp_buf child = GP_BUF_INIT;
    gp_error_t err;

    err = gp_path_join(&child, parent, name);
    if (err != GP_OK) {
        gp_buf_free(&child);
        return err;
    }

    if (is_dir) {
        err = gp_fs_rmdir_recursive(child.data);
    } else {
        err = gp_fs_remove(child.data);
    }
    gp_buf_free(&child);
    return err;
}

GP_INTERNAL gp_error_t gp_fs_rmdir_recursive(const char *path) {
    gp_error_t err;
    if (!path) return gp_set_error(GP_ERR_INVALID_ARG, "path is NULL");
    if (!gp_fs_exists(path)) return GP_OK;

    if (!gp_fs_is_dir(path)) {
        return gp_fs_remove(path);
    }

    err = gp_fs_listdir(path, gp_rmdir_cb, (void *)path);
    if (err != GP_OK) return err;

#ifdef _WIN32
    if (_rmdir(path) != 0) {
        return gp_set_error(GP_ERR_IO, "rmdir failed for %s: %s", path, strerror(errno));
    }
#else
    if (rmdir(path) != 0) {
        return gp_set_error(GP_ERR_IO, "rmdir failed for %s: %s", path, strerror(errno));
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_rename(const char *old_path, const char *new_path) {
    if (!old_path || !new_path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid rename arguments");
    }
#ifdef _WIN32
    if (!MoveFileExA(old_path, new_path, MOVEFILE_REPLACE_EXISTING)) {
        return gp_set_error(GP_ERR_IO, "MoveFileEx failed: %s -> %s", old_path, new_path);
    }
#else
    if (rename(old_path, new_path) != 0) {
        return gp_set_error(GP_ERR_IO, "rename failed (%s -> %s): %s", old_path, new_path, strerror(errno));
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_fs_listdir(const char *dir_path, gp_dir_cb cb, void *payload) {
    if (!dir_path || !cb) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid listdir arguments");
    }

#ifdef _WIN32
    gp_buf pattern = GP_BUF_INIT;
    WIN32_FIND_DATAA ffd;
    HANDLE h;
    gp_error_t err = gp_path_join(&pattern, dir_path, "*");
    if (err != GP_OK) {
        gp_buf_free(&pattern);
        return err;
    }
    h = FindFirstFileA(pattern.data, &ffd);
    gp_buf_free(&pattern);
    if (h == INVALID_HANDLE_VALUE) {
        return gp_set_error(GP_ERR_IO, "FindFirstFile failed for %s", dir_path);
    }
    do {
        if (strcmp(ffd.cFileName, ".") == 0 || strcmp(ffd.cFileName, "..") == 0) {
            continue;
        }
        bool is_dir = (ffd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        err = cb(ffd.cFileName, is_dir, payload);
        if (err != GP_OK) {
            FindClose(h);
            return err;
        }
    } while (FindNextFileA(h, &ffd));
    FindClose(h);
    return GP_OK;
#else
    DIR *dir = opendir(dir_path);
    struct dirent *ent;
    gp_buf full = GP_BUF_INIT;
    gp_error_t err = GP_OK;

    if (!dir) {
        if (errno == ENOENT) {
            return gp_set_error(GP_ERR_NOT_FOUND, "directory not found: %s", dir_path);
        }
        return gp_set_error(GP_ERR_IO, "opendir failed for %s: %s", dir_path, strerror(errno));
    }

    while ((ent = readdir(dir)) != NULL) {
        gp_stat_info st;
        if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) {
            continue;
        }
        err = gp_path_join(&full, dir_path, ent->d_name);
        if (err != GP_OK) break;

        if (gp_fs_stat(full.data, &st) != GP_OK) {
            continue;
        }
        err = cb(ent->d_name, st.is_dir, payload);
        if (err != GP_OK) break;
    }

    gp_buf_free(&full);
    closedir(dir);
    return err;
#endif
}

GP_INTERNAL gp_error_t gp_fs_getcwd(gp_buf *out) {
    char tmp[4096];
    if (!out) return gp_set_error(GP_ERR_INVALID_ARG, "out is NULL");
    gp_buf_clear(out);
#ifdef _WIN32
    if (!_getcwd(tmp, sizeof(tmp))) {
        return gp_set_error(GP_ERR_IO, "getcwd failed: %s", strerror(errno));
    }
#else
    if (!getcwd(tmp, sizeof(tmp))) {
        return gp_set_error(GP_ERR_IO, "getcwd failed: %s", strerror(errno));
    }
#endif
    return gp_buf_puts(out, tmp);
}

/* --- Atomic Lockfile --- */

GP_INTERNAL gp_error_t gp_lockfile_acquire(gp_lockfile *lock, const char *target_path) {
    gp_buf dir = GP_BUF_INIT;
    gp_error_t err;

    if (!lock || !target_path) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid lockfile arguments");
    }

    memset(lock, 0, sizeof(*lock));
    lock->fd = -1;

    err = gp_buf_puts(&lock->target_path, target_path);
    if (err != GP_OK) goto fail;
    err = gp_buf_printf(&lock->lock_path, "%s.lock", target_path);
    if (err != GP_OK) goto fail;

    err = gp_path_dirname(&dir, target_path);
    if (err != GP_OK) goto fail;
    if (dir.len > 0 && strcmp(dir.data, ".") != 0) {
        err = gp_fs_mkdir_p(dir.data);
        if (err != GP_OK) goto fail;
    }
    gp_buf_free(&dir);

#ifdef _WIN32
    {
        HANDLE h = CreateFileA(
            lock->lock_path.data,
            GENERIC_WRITE,
            0,
            NULL,
            CREATE_NEW,
            FILE_ATTRIBUTE_NORMAL,
            NULL
        );
        if (h == INVALID_HANDLE_VALUE) {
            DWORD e = GetLastError();
            err = (e == ERROR_FILE_EXISTS)
                ? gp_set_error(GP_ERR_LOCKED, "lockfile already exists: %s", lock->lock_path.data)
                : gp_set_error(GP_ERR_IO, "failed to create lockfile: %s", lock->lock_path.data);
            goto fail;
        }
        lock->win_handle = (void *)h;
    }
#else
    lock->fd = open(lock->lock_path.data, O_WRONLY | O_CREAT | O_EXCL, 0666);
    if (lock->fd < 0) {
        if (errno == EEXIST) {
            err = gp_set_error(GP_ERR_LOCKED, "lockfile already exists: %s", lock->lock_path.data);
        } else {
            err = gp_set_error(GP_ERR_IO, "cannot create lockfile %s: %s", lock->lock_path.data, strerror(errno));
        }
        goto fail;
    }
#endif

    lock->active = true;
    return GP_OK;

fail:
    gp_buf_free(&dir);
    gp_buf_free(&lock->target_path);
    gp_buf_free(&lock->lock_path);
    return err;
}

GP_INTERNAL gp_error_t gp_lockfile_write(gp_lockfile *lock, const void *data, size_t len) {
    if (!lock || !lock->active) {
        return gp_set_error(GP_ERR_INVALID_ARG, "lockfile is not active");
    }
    if (len == 0) return GP_OK;
    if (!data) return gp_set_error(GP_ERR_INVALID_ARG, "data is NULL");

#ifdef _WIN32
    {
        const uint8_t *p = (const uint8_t *)data;
        size_t remaining = len;
        while (remaining > 0) {
            DWORD chunk = (remaining > 0x7FFFFFFFu) ? 0x7FFFFFFFu : (DWORD)remaining;
            DWORD written = 0;
            if (!WriteFile((HANDLE)lock->win_handle, p, chunk, &written, NULL) || written != chunk) {
                return gp_set_error(GP_ERR_IO, "WriteFile failed on lockfile %s", lock->lock_path.data);
            }
            p += written;
            remaining -= written;
        }
    }
#else
    {
        const uint8_t *p = (const uint8_t *)data;
        size_t remaining = len;
        while (remaining > 0) {
            ssize_t n = write(lock->fd, p, remaining);
            if (n < 0) {
                if (errno == EINTR) continue;
                return gp_set_error(GP_ERR_IO, "write failed on lockfile %s: %s", lock->lock_path.data, strerror(errno));
            }
            p += (size_t)n;
            remaining -= (size_t)n;
        }
    }
#endif
    return GP_OK;
}

GP_INTERNAL gp_error_t gp_lockfile_commit(gp_lockfile *lock) {
    gp_error_t err;
    if (!lock || !lock->active) {
        return gp_set_error(GP_ERR_INVALID_ARG, "lockfile is not active");
    }

#ifdef _WIN32
    CloseHandle((HANDLE)lock->win_handle);
    lock->win_handle = NULL;
#else
    if (close(lock->fd) != 0) {
        lock->fd = -1;
        gp_lockfile_rollback(lock);
        return gp_set_error(GP_ERR_IO, "close failed on lockfile");
    }
    lock->fd = -1;
#endif

    err = gp_fs_rename(lock->lock_path.data, lock->target_path.data);
    if (err != GP_OK) {
        remove(lock->lock_path.data);
    }

    lock->active = false;
    gp_buf_free(&lock->target_path);
    gp_buf_free(&lock->lock_path);
    return err;
}

GP_INTERNAL void gp_lockfile_rollback(gp_lockfile *lock) {
    if (!lock) return;
#ifdef _WIN32
    if (lock->win_handle) {
        CloseHandle((HANDLE)lock->win_handle);
        lock->win_handle = NULL;
    }
#else
    if (lock->fd >= 0) {
        close(lock->fd);
        lock->fd = -1;
    }
#endif
    if (lock->active && lock->lock_path.data) {
        remove(lock->lock_path.data);
    }
    lock->active = false;
    gp_buf_free(&lock->target_path);
    gp_buf_free(&lock->lock_path);
}
/* --- END src/platform.c --- */

/* --- BEGIN src/sha1.c --- */
#include <string.h>

static uint32_t gp_rol32(uint32_t v, unsigned int bits) {
    return (v << bits) | (v >> (32u - bits));
}

static void gp_sha1_transform(uint32_t state[5], const uint8_t block[64]) {
    uint32_t w[80];
    uint32_t a, b, c, d, e;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = ((uint32_t)block[i * 4 + 0] << 24) |
               ((uint32_t)block[i * 4 + 1] << 16) |
               ((uint32_t)block[i * 4 + 2] <<  8) |
               ((uint32_t)block[i * 4 + 3]);
    }
    for (i = 16; i < 80; i++) {
        w[i] = gp_rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }

    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];

    for (i = 0; i < 80; i++) {
        uint32_t f, k, temp;
        if (i < 20) {
            f = (b & c) | ((~b) & d);
            k = 0x5A827999u;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1u;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDCu;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6u;
        }
        temp = gp_rol32(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = gp_rol32(b, 30);
        b = a;
        a = temp;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

GP_INTERNAL void gp_sha1_init(gp_sha1_ctx *ctx) {
    ctx->state[0] = 0x67452301u;
    ctx->state[1] = 0xEFCDAB89u;
    ctx->state[2] = 0x98BADCFEu;
    ctx->state[3] = 0x10325476u;
    ctx->state[4] = 0xC3D2E1F0u;
    ctx->bit_count = 0;
    ctx->buf_len = 0;
}

GP_INTERNAL void gp_sha1_update(gp_sha1_ctx *ctx, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    if (len == 0) return;

    ctx->bit_count += (uint64_t)len * 8u;

    if (ctx->buf_len > 0) {
        size_t take = 64u - ctx->buf_len;
        if (take > len) take = len;
        memcpy(ctx->buffer + ctx->buf_len, p, take);
        ctx->buf_len += take;
        p += take;
        len -= take;
        if (ctx->buf_len == 64u) {
            gp_sha1_transform(ctx->state, ctx->buffer);
            ctx->buf_len = 0;
        }
    }

    while (len >= 64u) {
        gp_sha1_transform(ctx->state, p);
        p += 64u;
        len -= 64u;
    }

    if (len > 0) {
        memcpy(ctx->buffer, p, len);
        ctx->buf_len = len;
    }
}

GP_INTERNAL void gp_sha1_final(gp_sha1_ctx *ctx, uint8_t digest[GP_OID_RAW_SIZE]) {
    uint64_t bits = ctx->bit_count;
    uint8_t pad = 0x80u;
    uint8_t zero = 0x00u;
    uint8_t len_be[8];
    int i;

    gp_sha1_update(ctx, &pad, 1);
    while (ctx->buf_len != 56u) {
        gp_sha1_update(ctx, &zero, 1);
    }

    for (i = 0; i < 8; i++) {
        len_be[i] = (uint8_t)((bits >> (56 - i * 8)) & 0xFFu);
    }
    gp_sha1_update(ctx, len_be, 8);

    for (i = 0; i < 5; i++) {
        digest[i * 4 + 0] = (uint8_t)((ctx->state[i] >> 24) & 0xFFu);
        digest[i * 4 + 1] = (uint8_t)((ctx->state[i] >> 16) & 0xFFu);
        digest[i * 4 + 2] = (uint8_t)((ctx->state[i] >>  8) & 0xFFu);
        digest[i * 4 + 3] = (uint8_t)( ctx->state[i]        & 0xFFu);
    }
}

GP_INTERNAL void gp_sha1_compute(const void *data, size_t len, gp_oid *out) {
    gp_sha1_ctx ctx;
    gp_sha1_init(&ctx);
    gp_sha1_update(&ctx, data, len);
    gp_sha1_final(&ctx, out->raw);
}

/* --- Public OID API --- */

static int gp_hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

GP_API gp_error_t gp_oid_from_hex(gp_oid *out, const char *hex) {
    int i;
    if (!out || !hex) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid oid_from_hex arguments");
    }
    for (i = 0; i < GP_OID_RAW_SIZE; i++) {
        int hi = gp_hex_val(hex[i * 2]);
        int lo = gp_hex_val(hex[i * 2 + 1]);
        if (hi < 0 || lo < 0) {
            return gp_set_error(GP_ERR_INVALID_ARG, "invalid hex character in OID");
        }
        out->raw[i] = (uint8_t)((hi << 4) | lo);
    }
    if (hex[40] != '\0') {
        return gp_set_error(GP_ERR_INVALID_ARG, "OID hex string must be 40 characters");
    }
    return GP_OK;
}

GP_API void gp_oid_to_hex(const gp_oid *oid, char out_hex[GP_OID_HEX_SIZE]) {
    static const char digits[] = "0123456789abcdef";
    int i;
    if (!oid || !out_hex) return;
    for (i = 0; i < GP_OID_RAW_SIZE; i++) {
        out_hex[i * 2 + 0] = digits[(oid->raw[i] >> 4) & 0x0Fu];
        out_hex[i * 2 + 1] = digits[ oid->raw[i]       & 0x0Fu];
    }
    out_hex[40] = '\0';
}

GP_API int gp_oid_cmp(const gp_oid *a, const gp_oid *b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    return memcmp(a->raw, b->raw, GP_OID_RAW_SIZE);
}

GP_API bool gp_oid_equal(const gp_oid *a, const gp_oid *b) {
    return gp_oid_cmp(a, b) == 0;
}

GP_API bool gp_oid_is_zero(const gp_oid *oid) {
    int i;
    if (!oid) return true;
    for (i = 0; i < GP_OID_RAW_SIZE; i++) {
        if (oid->raw[i] != 0) return false;
    }
    return true;
}
/* --- END src/sha1.c --- */

/* --- BEGIN src/zlib.c --- */
#include <stdlib.h>
#include <string.h>

/* ============================================================================
 * Adler-32 (RFC 1950)
 * ============================================================================ */

GP_INTERNAL uint32_t gp_adler32(const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint32_t s1 = 1u;
    uint32_t s2 = 0u;
    size_t i;

    for (i = 0; i < len; i++) {
        s1 = (s1 + p[i]) % 65521u;
        s2 = (s2 + s1) % 65521u;
    }
    return (s2 << 16) | s1;
}

/* ============================================================================
 * Shared DEFLATE Tables (RFC 1951)
 * ============================================================================ */

static const uint16_t gp_len_base[29] = {
    3, 4, 5, 6, 7, 8, 9, 10,
    11, 13, 15, 17, 19, 23, 27, 31,
    35, 43, 51, 59, 67, 83, 99, 115,
    131, 163, 195, 227, 258
};

static const uint8_t gp_len_extra[29] = {
    0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 1, 1, 2, 2, 2, 2,
    3, 3, 3, 3, 4, 4, 4, 4,
    5, 5, 5, 5, 0
};

static const uint16_t gp_dist_base[30] = {
    1, 2, 3, 4, 5, 7, 9, 13,
    17, 25, 33, 49, 65, 97, 129, 193,
    257, 385, 513, 769, 1025, 1537, 2049, 3073,
    4097, 6145, 8193, 12289, 16385, 24577
};

static const uint8_t gp_dist_extra[30] = {
    0, 0, 0, 0, 1, 1, 2, 2,
    3, 3, 4, 4, 5, 5, 6, 6,
    7, 7, 8, 8, 9, 9, 10, 10,
    11, 11, 12, 12, 13, 13
};

static const uint8_t gp_cl_order[19] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
};

/* ============================================================================
 * INFLATE (Decompression)
 * ============================================================================ */

#define GP_HUFF_MAX_BITS 15
#define GP_HUFF_MAX_SYMS 288

typedef struct gp_huff_tree {
    uint16_t count[GP_HUFF_MAX_BITS + 1];
    uint16_t symbols[GP_HUFF_MAX_SYMS];
} gp_huff_tree;

typedef struct gp_bit_reader {
    const uint8_t *data;
    size_t         len;
    size_t         pos;
    uint32_t       bit_buf;
    int            bit_count;
} gp_bit_reader;

static int gp_br_read_bits(gp_bit_reader *br, int n, uint32_t *out) {
    while (br->bit_count < n) {
        if (br->pos >= br->len) {
            return -1;
        }
        br->bit_buf |= ((uint32_t)br->data[br->pos++]) << br->bit_count;
        br->bit_count += 8;
    }
    *out = br->bit_buf & ((1u << n) - 1u);
    br->bit_buf >>= n;
    br->bit_count -= n;
    return 0;
}

static void gp_br_align_byte(gp_bit_reader *br) {
    int drop = br->bit_count & 7;
    br->bit_buf >>= drop;
    br->bit_count -= drop;
    /* Push back any whole buffered bytes into pos */
    while (br->bit_count >= 8) {
        br->pos--;
        br->bit_count -= 8;
    }
    br->bit_buf = 0;
    br->bit_count = 0;
}

static int gp_huff_build(gp_huff_tree *tree, const uint8_t *lengths, int num_syms) {
    uint16_t offs[GP_HUFF_MAX_BITS + 1];
    int i, left;

    memset(tree->count, 0, sizeof(tree->count));
    for (i = 0; i < num_syms; i++) {
        if (lengths[i] > GP_HUFF_MAX_BITS) return -1;
        tree->count[lengths[i]]++;
    }

    if (tree->count[0] == num_syms) {
        return 0; /* empty tree */
    }

    left = 1;
    for (i = 1; i <= GP_HUFF_MAX_BITS; i++) {
        left <<= 1;
        left -= (int)tree->count[i];
        if (left < 0) return -1; /* oversubscribed */
    }

    offs[1] = 0;
    for (i = 1; i < GP_HUFF_MAX_BITS; i++) {
        offs[i + 1] = (uint16_t)(offs[i] + tree->count[i]);
    }

    for (i = 0; i < num_syms; i++) {
        if (lengths[i] != 0) {
            tree->symbols[offs[lengths[i]]++] = (uint16_t)i;
        }
    }
    return 0;
}

static int gp_huff_decode(gp_bit_reader *br, const gp_huff_tree *tree, uint16_t *out_sym) {
    int code = 0;
    int first = 0;
    int index = 0;
    int len;

    for (len = 1; len <= GP_HUFF_MAX_BITS; len++) {
        uint32_t bit;
        int count;
        if (gp_br_read_bits(br, 1, &bit) != 0) return -1;
        code |= (int)bit;
        count = (int)tree->count[len];
        if (code - count < first) {
            *out_sym = tree->symbols[index + (code - first)];
            return 0;
        }
        index += count;
        first += count;
        first <<= 1;
        code <<= 1;
    }
    return -1;
}

static gp_error_t gp_inflate_block_huff(
    gp_bit_reader *br,
    const gp_huff_tree *lit_tree,
    const gp_huff_tree *dist_tree,
    gp_buf *out
) {
    for (;;) {
        uint16_t sym = 0;
        if (gp_huff_decode(br, lit_tree, &sym) != 0) {
            return gp_set_error(GP_ERR_ZLIB, "corrupt huffman symbol");
        }
        if (sym < 256) {
            gp_error_t err = gp_buf_putc(out, (char)(uint8_t)sym);
            if (err != GP_OK) return err;
        } else if (sym == 256) {
            return GP_OK; /* end of block */
        } else {
            int len_idx = (int)sym - 257;
            uint32_t extra = 0;
            size_t match_len, match_dist, i;
            uint16_t dist_sym = 0;
            gp_error_t err;

            if (len_idx < 0 || len_idx >= 29) {
                return gp_set_error(GP_ERR_ZLIB, "invalid length symbol %u", (unsigned)sym);
            }
            if (gp_len_extra[len_idx] > 0) {
                if (gp_br_read_bits(br, gp_len_extra[len_idx], &extra) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "truncated length extra bits");
                }
            }
            match_len = (size_t)gp_len_base[len_idx] + (size_t)extra;

            if (gp_huff_decode(br, dist_tree, &dist_sym) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt distance symbol");
            }
            if (dist_sym >= 30) {
                return gp_set_error(GP_ERR_ZLIB, "invalid distance symbol %u", (unsigned)dist_sym);
            }
            extra = 0;
            if (gp_dist_extra[dist_sym] > 0) {
                if (gp_br_read_bits(br, gp_dist_extra[dist_sym], &extra) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "truncated distance extra bits");
                }
            }
            match_dist = (size_t)gp_dist_base[dist_sym] + (size_t)extra;
            if (match_dist == 0 || match_dist > out->len) {
                return gp_set_error(GP_ERR_ZLIB, "invalid LZ77 back-reference distance");
            }

            err = gp_buf_reserve(out, match_len);
            if (err != GP_OK) return err;

            /* Byte-by-byte copy handles overlapping match_len > match_dist */
            for (i = 0; i < match_len; i++) {
                out->data[out->len] = out->data[out->len - match_dist];
                out->len++;
            }
            out->data[out->len] = '\0';
        }
    }
}

GP_INTERNAL gp_error_t gp_zlib_inflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out,
    size_t     *out_consumed
) {
    const uint8_t *bytes = (const uint8_t *)in;
    gp_bit_reader br;
    uint8_t cmf, flg;
    uint32_t bfinal = 0;
    uint32_t expected_adler, actual_adler;
    gp_error_t err;

    if (!in || !out) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid zlib_inflate arguments");
    }
    if (in_len < 6) {
        return gp_set_error(GP_ERR_ZLIB, "zlib stream too short (%zu bytes)", in_len);
    }

    cmf = bytes[0];
    flg = bytes[1];
    if ((cmf & 0x0Fu) != 8u || (cmf >> 4) > 7u) {
        return gp_set_error(GP_ERR_ZLIB, "unsupported zlib compression method/window");
    }
    if ((((unsigned)cmf * 256u + (unsigned)flg) % 31u) != 0u) {
        return gp_set_error(GP_ERR_ZLIB, "invalid zlib header checksum");
    }
    if (flg & 0x20u) {
        return gp_set_error(GP_ERR_ZLIB, "preset zlib dictionary not supported");
    }

    gp_buf_clear(out);
    err = gp_buf_put(out, "", 0);
    if (err != GP_OK) return err;

    br.data = bytes;
    br.len = in_len;
    br.pos = 2;
    br.bit_buf = 0;
    br.bit_count = 0;

    do {
        uint32_t btype = 0;
        if (gp_br_read_bits(&br, 1, &bfinal) != 0 ||
            gp_br_read_bits(&br, 2, &btype) != 0) {
            return gp_set_error(GP_ERR_ZLIB, "truncated deflate block header");
        }

        if (btype == 0) {
            /* Stored (uncompressed) block */
            uint16_t len, nlen;
            gp_br_align_byte(&br);
            if (br.pos + 4 > br.len) {
                return gp_set_error(GP_ERR_ZLIB, "truncated stored block header");
            }
            len  = (uint16_t)(br.data[br.pos] | ((uint16_t)br.data[br.pos + 1] << 8));
            nlen = (uint16_t)(br.data[br.pos + 2] | ((uint16_t)br.data[br.pos + 3] << 8));
            br.pos += 4;
            if ((uint16_t)(len ^ 0xFFFFu) != nlen) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt stored block length");
            }
            if (br.pos + len > br.len) {
                return gp_set_error(GP_ERR_ZLIB, "truncated stored block payload");
            }
            err = gp_buf_put(out, br.data + br.pos, len);
            if (err != GP_OK) return err;
            br.pos += len;
        } else if (btype == 1) {
            /* Fixed Huffman block */
            uint8_t lit_lens[288];
            uint8_t dist_lens[32];
            gp_huff_tree lit_tree, dist_tree;
            int i;

            for (i = 0; i <= 143; i++) lit_lens[i] = 8;
            for (i = 144; i <= 255; i++) lit_lens[i] = 9;
            for (i = 256; i <= 279; i++) lit_lens[i] = 7;
            for (i = 280; i <= 287; i++) lit_lens[i] = 8;
            for (i = 0; i < 32; i++) dist_lens[i] = 5;

            gp_huff_build(&lit_tree, lit_lens, 288);
            gp_huff_build(&dist_tree, dist_lens, 32);

            err = gp_inflate_block_huff(&br, &lit_tree, &dist_tree, out);
            if (err != GP_OK) return err;
        } else if (btype == 2) {
            /* Dynamic Huffman block */
            uint32_t hlit_r = 0, hdist_r = 0, hclen_r = 0;
            int hlit, hdist, hclen, i, total;
            uint8_t cl_lens[19];
            uint8_t all_lens[288 + 32];
            gp_huff_tree cl_tree, lit_tree, dist_tree;

            if (gp_br_read_bits(&br, 5, &hlit_r) != 0 ||
                gp_br_read_bits(&br, 5, &hdist_r) != 0 ||
                gp_br_read_bits(&br, 4, &hclen_r) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "truncated dynamic huffman header");
            }

            hlit  = (int)hlit_r + 257;
            hdist = (int)hdist_r + 1;
            hclen = (int)hclen_r + 4;
            if (hlit > 286 || hdist > 30) {
                return gp_set_error(GP_ERR_ZLIB, "invalid dynamic huffman counts");
            }

            memset(cl_lens, 0, sizeof(cl_lens));
            for (i = 0; i < hclen; i++) {
                uint32_t v = 0;
                if (gp_br_read_bits(&br, 3, &v) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "truncated code-length table");
                }
                cl_lens[gp_cl_order[i]] = (uint8_t)v;
            }
            if (gp_huff_build(&cl_tree, cl_lens, 19) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt code-length huffman tree");
            }

            total = hlit + hdist;
            i = 0;
            while (i < total) {
                uint16_t sym = 0;
                if (gp_huff_decode(&br, &cl_tree, &sym) != 0) {
                    return gp_set_error(GP_ERR_ZLIB, "corrupt dynamic code length");
                }
                if (sym < 16) {
                    all_lens[i++] = (uint8_t)sym;
                } else {
                    uint8_t repeat_val = 0;
                    uint32_t extra = 0;
                    int repeat_count = 0;
                    if (sym == 16) {
                        if (i == 0 || gp_br_read_bits(&br, 2, &extra) != 0) {
                            return gp_set_error(GP_ERR_ZLIB, "invalid RLE 16 in dynamic tree");
                        }
                        repeat_val = all_lens[i - 1];
                        repeat_count = 3 + (int)extra;
                    } else if (sym == 17) {
                        if (gp_br_read_bits(&br, 3, &extra) != 0) {
                            return gp_set_error(GP_ERR_ZLIB, "invalid RLE 17 in dynamic tree");
                        }
                        repeat_val = 0;
                        repeat_count = 3 + (int)extra;
                    } else if (sym == 18) {
                        if (gp_br_read_bits(&br, 7, &extra) != 0) {
                            return gp_set_error(GP_ERR_ZLIB, "invalid RLE 18 in dynamic tree");
                        }
                        repeat_val = 0;
                        repeat_count = 11 + (int)extra;
                    } else {
                        return gp_set_error(GP_ERR_ZLIB, "invalid RLE symbol %u", (unsigned)sym);
                    }
                    if (i + repeat_count > total) {
                        return gp_set_error(GP_ERR_ZLIB, "RLE overflow in dynamic tree");
                    }
                    while (repeat_count-- > 0) {
                        all_lens[i++] = repeat_val;
                    }
                }
            }

            if (gp_huff_build(&lit_tree, all_lens, hlit) != 0 ||
                gp_huff_build(&dist_tree, all_lens + hlit, hdist) != 0) {
                return gp_set_error(GP_ERR_ZLIB, "corrupt dynamic lit/dist huffman trees");
            }

            err = gp_inflate_block_huff(&br, &lit_tree, &dist_tree, out);
            if (err != GP_OK) return err;
        } else {
            return gp_set_error(GP_ERR_ZLIB, "invalid deflate block type 3");
        }
    } while (!bfinal);

    gp_br_align_byte(&br);
    if (br.pos + 4 > br.len) {
        return gp_set_error(GP_ERR_ZLIB, "truncated zlib Adler-32 trailer");
    }

    expected_adler = ((uint32_t)br.data[br.pos + 0] << 24) |
                     ((uint32_t)br.data[br.pos + 1] << 16) |
                     ((uint32_t)br.data[br.pos + 2] <<  8) |
                     ((uint32_t)br.data[br.pos + 3]);
    br.pos += 4;

    actual_adler = gp_adler32(out->data, out->len);
    if (actual_adler != expected_adler) {
        return gp_set_error(GP_ERR_ZLIB, "zlib Adler-32 checksum mismatch");
    }

    if (out_consumed) {
        *out_consumed = br.pos;
    }
    return GP_OK;
}

/* ============================================================================
 * DEFLATE (Compression using LZ77 + Fixed Huffman, RFC 1950/1951)
 * ============================================================================ */

typedef struct gp_bit_writer {
    gp_buf  *out;
    uint32_t bit_buf;
    int      bit_count;
} gp_bit_writer;

static gp_error_t gp_bw_write_bits(gp_bit_writer *bw, uint32_t val, int n) {
    bw->bit_buf |= (val << bw->bit_count);
    bw->bit_count += n;
    while (bw->bit_count >= 8) {
        gp_error_t err = gp_buf_putc(bw->out, (char)(uint8_t)(bw->bit_buf & 0xFFu));
        if (err != GP_OK) return err;
        bw->bit_buf >>= 8;
        bw->bit_count -= 8;
    }
    return GP_OK;
}

static gp_error_t gp_bw_flush(gp_bit_writer *bw) {
    if (bw->bit_count > 0) {
        gp_error_t err = gp_buf_putc(bw->out, (char)(uint8_t)(bw->bit_buf & 0xFFu));
        if (err != GP_OK) return err;
        bw->bit_buf = 0;
        bw->bit_count = 0;
    }
    return GP_OK;
}

static uint32_t gp_bit_reverse(uint32_t v, int bits) {
    uint32_t r = 0;
    int i;
    for (i = 0; i < bits; i++) {
        r = (r << 1) | (v & 1u);
        v >>= 1;
    }
    return r;
}

static gp_error_t gp_bw_write_fixed_lit(gp_bit_writer *bw, uint32_t sym) {
    uint32_t code;
    int bits;
    if (sym <= 143) {
        code = 0x30u + sym;
        bits = 8;
    } else if (sym <= 255) {
        code = 0x190u + (sym - 144u);
        bits = 9;
    } else if (sym <= 279) {
        code = sym - 256u;
        bits = 7;
    } else {
        code = 0xC0u + (sym - 280u);
        bits = 8;
    }
    return gp_bw_write_bits(bw, gp_bit_reverse(code, bits), bits);
}

static gp_error_t gp_bw_write_match(gp_bit_writer *bw, size_t len, size_t dist) {
    int li, di;
    gp_error_t err;

    for (li = 0; li < 28; li++) {
        if (len < gp_len_base[li + 1]) break;
    }
    err = gp_bw_write_fixed_lit(bw, (uint32_t)(257 + li));
    if (err != GP_OK) return err;
    if (gp_len_extra[li] > 0) {
        err = gp_bw_write_bits(bw, (uint32_t)(len - gp_len_base[li]), gp_len_extra[li]);
        if (err != GP_OK) return err;
    }

    for (di = 0; di < 29; di++) {
        if (dist < gp_dist_base[di + 1]) break;
    }
    err = gp_bw_write_bits(bw, gp_bit_reverse((uint32_t)di, 5), 5);
    if (err != GP_OK) return err;
    if (gp_dist_extra[di] > 0) {
        err = gp_bw_write_bits(bw, (uint32_t)(dist - gp_dist_base[di]), gp_dist_extra[di]);
        if (err != GP_OK) return err;
    }
    return GP_OK;
}

#define GP_LZ_HASH_BITS 14
#define GP_LZ_HASH_SIZE (1 << GP_LZ_HASH_BITS)
#define GP_LZ_WINDOW    32768u

static uint32_t gp_lz_hash3(const uint8_t *p) {
    uint32_t v = ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[2];
    return ((v * 2654435761u) >> (32 - GP_LZ_HASH_BITS)) & (GP_LZ_HASH_SIZE - 1u);
}

GP_INTERNAL gp_error_t gp_zlib_deflate(
    const void *in,
    size_t      in_len,
    gp_buf     *out
) {
    const uint8_t *src = (const uint8_t *)in;
    gp_bit_writer bw;
    int32_t *head = NULL;
    uint32_t adler;
    uint8_t trailer[4];
    size_t pos = 0;
    gp_error_t err;

    if (!out || (in_len > 0 && !in)) {
        return gp_set_error(GP_ERR_INVALID_ARG, "invalid zlib_deflate arguments");
    }

    gp_buf_clear(out);

    /* RFC 1950 zlib header: CMF=0x78 (deflate, 32K), FLG=0x9C (default) */
    err = gp_buf_putc(out, (char)0x78);
    if (err != GP_OK) return err;
    err = gp_buf_putc(out, (char)0x9C);
    if (err != GP_OK) return err;

    bw.out = out;
    bw.bit_buf = 0;
    bw.bit_count = 0;

    /* Single final block with Fixed Huffman (BFINAL=1, BTYPE=01) */
    err = gp_bw_write_bits(&bw, 1u, 1);
    if (err != GP_OK) return err;
    err = gp_bw_write_bits(&bw, 1u, 2);
    if (err != GP_OK) return err;

    if (in_len >= 3) {
        size_t i;
        head = (int32_t *)malloc(GP_LZ_HASH_SIZE * sizeof(int32_t));
        if (!head) {
            return gp_set_error(GP_ERR_NOMEM, "out of memory for deflate hash table");
        }
        for (i = 0; i < GP_LZ_HASH_SIZE; i++) {
            head[i] = -1;
        }
    }

    while (pos < in_len) {
        size_t best_len = 0;
        size_t best_dist = 0;

        if (head && pos + 3 <= in_len) {
            uint32_t h = gp_lz_hash3(src + pos);
            int32_t prev = head[h];
            head[h] = (int32_t)pos;

            if (prev >= 0 && (pos - (size_t)prev) <= GP_LZ_WINDOW) {
                size_t dist = pos - (size_t)prev;
                size_t max_len = in_len - pos;
                size_t mlen = 0;
                if (max_len > 258) max_len = 258;
                while (mlen < max_len && src[(size_t)prev + mlen] == src[pos + mlen]) {
                    mlen++;
                }
                if (mlen >= 3) {
                    best_len = mlen;
                    best_dist = dist;
                }
            }
        }

        if (best_len >= 3) {
            size_t k;
            err = gp_bw_write_match(&bw, best_len, best_dist);
            if (err != GP_OK) {
                free(head);
                return err;
            }
            /* Update hash entries for intermediate positions */
            for (k = 1; k < best_len && pos + k + 3 <= in_len; k++) {
                head[gp_lz_hash3(src + pos + k)] = (int32_t)(pos + k);
            }
            pos += best_len;
        } else {
            err = gp_bw_write_fixed_lit(&bw, src[pos]);
            if (err != GP_OK) {
                free(head);
                return err;
            }
            pos++;
        }
    }

    free(head);

    /* End-of-block symbol 256 */
    err = gp_bw_write_fixed_lit(&bw, 256);
    if (err != GP_OK) return err;
    err = gp_bw_flush(&bw);
    if (err != GP_OK) return err;

    /* Adler-32 trailer (big-endian) */
    adler = gp_adler32(in, in_len);
    trailer[0] = (uint8_t)((adler >> 24) & 0xFFu);
    trailer[1] = (uint8_t)((adler >> 16) & 0xFFu);
    trailer[2] = (uint8_t)((adler >>  8) & 0xFFu);
    trailer[3] = (uint8_t)( adler        & 0xFFu);
    return gp_buf_put(out, trailer, 4);
}
/* --- END src/zlib.c --- */

#endif /* GITPORT_IMPLEMENTATION_INCLUDED */
#endif /* GITPORT_IMPLEMENTATION */
