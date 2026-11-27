#ifndef GITPORT_INTERNAL_ZLIB_H
#define GITPORT_INTERNAL_ZLIB_H

#include "internal/buf.h"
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
