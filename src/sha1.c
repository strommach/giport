#include "internal/sha1.h"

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
