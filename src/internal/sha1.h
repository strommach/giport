#ifndef GITPORT_INTERNAL_SHA1_H
#define GITPORT_INTERNAL_SHA1_H

#include "internal/common_internal.h"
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
