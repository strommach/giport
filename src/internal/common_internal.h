#ifndef GITPORT_INTERNAL_COMMON_H
#define GITPORT_INTERNAL_COMMON_H

#include "gitport/common.h"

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
