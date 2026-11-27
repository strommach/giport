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

#endif /* GITPORT_IMPLEMENTATION_INCLUDED */
#endif /* GITPORT_IMPLEMENTATION */
