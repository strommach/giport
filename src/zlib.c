#include "internal/zlib.h"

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
