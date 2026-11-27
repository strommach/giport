#include "internal/common_internal.h"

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
