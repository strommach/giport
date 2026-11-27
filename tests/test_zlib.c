#include "internal/zlib.h"
#include "test_framework.h"

static void assert_roundtrip(const void *data, size_t len) {
    gp_buf compressed = GP_BUF_INIT;
    gp_buf decompressed = GP_BUF_INIT;
    size_t consumed = 0;

    TEST_ASSERT_OK(gp_zlib_deflate(data, len, &compressed));
    TEST_ASSERT(compressed.len >= 6);

    TEST_ASSERT_OK(gp_zlib_inflate(compressed.data, compressed.len, &decompressed, &consumed));
    TEST_ASSERT_EQ(consumed, compressed.len);
    TEST_ASSERT_EQ(decompressed.len, len);
    if (len > 0) {
        TEST_ASSERT_MEM_EQ(decompressed.data, data, len);
    }

    gp_buf_free(&compressed);
    gp_buf_free(&decompressed);
}

static void test_zlib_roundtrip_cases(void) {
    /* Empty */
    assert_roundtrip("", 0);

    /* Short text */
    {
        const char *s = "blob 12\0hello world\n";
        assert_roundtrip(s, 20);
    }

    /* Highly repetitive text (exercises overlapping LZ77 back-references) */
    {
        char rep[4096];
        size_t i;
        for (i = 0; i < sizeof(rep); i++) {
            rep[i] = (char)('A' + (i % 7));
        }
        assert_roundtrip(rep, sizeof(rep));

        gp_buf c = GP_BUF_INIT;
        TEST_ASSERT_OK(gp_zlib_deflate(rep, sizeof(rep), &c));
        TEST_ASSERT(c.len < 200); /* should compress dramatically */
        gp_buf_free(&c);
    }

    /* Pseudo-random incompressible binary payload (20 KB) */
    {
        uint8_t rnd[20000];
        uint32_t x = 0x12345678u;
        size_t i;
        for (i = 0; i < sizeof(rnd); i++) {
            x = x * 1664525u + 1013904223u;
            rnd[i] = (uint8_t)(x >> 24);
        }
        assert_roundtrip(rnd, sizeof(rnd));
    }
}

static void test_zlib_inflate_real_git_stream(void) {
    /*
     * Real zlib-compressed Git blob for "blob 12\0hello world\n"
     * produced by standard zlib (compress2 / git hash-object -w):
     */
    static const uint8_t git_obj[] = {
        0x78, 0x01, 0x4b, 0xca, 0xc9, 0x4f, 0x52, 0x30,
        0x34, 0x62, 0xc8, 0x48, 0xcd, 0xc9, 0xc9, 0x57,
        0x28, 0xcf, 0x2f, 0xca, 0x49, 0xe1, 0x02, 0x00,
        0x44, 0x11, 0x06, 0x89
    };
    const char expected[] = "blob 12\0hello world\n";
    gp_buf out = GP_BUF_INIT;
    size_t consumed = 0;

    TEST_ASSERT_OK(gp_zlib_inflate(git_obj, sizeof(git_obj), &out, &consumed));
    TEST_ASSERT_EQ(consumed, sizeof(git_obj));
    TEST_ASSERT_EQ(out.len, 20);
    TEST_ASSERT_MEM_EQ(out.data, expected, 20);

    gp_buf_free(&out);
}

static void test_zlib_corrupt_detection(void) {
    gp_buf out = GP_BUF_INIT;
    const uint8_t bad_hdr[] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    TEST_ASSERT_EQ(gp_zlib_inflate(bad_hdr, sizeof(bad_hdr), &out, NULL), GP_ERR_ZLIB);
    gp_buf_free(&out);
}

int main(void) {
    RUN_TEST(test_zlib_roundtrip_cases);
    RUN_TEST(test_zlib_inflate_real_git_stream);
    RUN_TEST(test_zlib_corrupt_detection);
    TEST_SUMMARY();
}
