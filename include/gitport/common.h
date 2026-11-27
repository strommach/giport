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
