#include "internal/sha1.h"
#include "test_framework.h"

static void assert_sha1_str(const char *input, size_t len, const char *expected_hex) {
    gp_oid oid;
    char hex[GP_OID_HEX_SIZE];
    gp_sha1_compute(input, len, &oid);
    gp_oid_to_hex(&oid, hex);
    TEST_ASSERT_STR_EQ(hex, expected_hex);
}

static void test_sha1_nist_vectors(void) {
    /* Empty string */
    assert_sha1_str("", 0, "da39a3ee5e6b4b0d3255bfef95601890afd80709");

    /* "abc" */
    assert_sha1_str("abc", 3, "a9993e364706816aba3e25717850c26c9cd0d89d");

    /* Multi-block NIST vector */
    {
        const char *msg = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
        assert_sha1_str(msg, strlen(msg), "84983e441c3bd26ebaae4aa1f95129e5e54670f1");
    }

    /* 1,000,000 'a's streamed */
    {
        gp_sha1_ctx ctx;
        gp_oid oid;
        char hex[GP_OID_HEX_SIZE];
        char block[1000];
        int i;

        memset(block, 'a', sizeof(block));
        gp_sha1_init(&ctx);
        for (i = 0; i < 1000; i++) {
            gp_sha1_update(&ctx, block, sizeof(block));
        }
        gp_sha1_final(&ctx, oid.raw);
        gp_oid_to_hex(&oid, hex);
        TEST_ASSERT_STR_EQ(hex, "34aa973cd4c4daa4f61eeb2bdbad27316534016f");
    }
}

static void test_git_blob_hash(void) {
    /* git hash-object for "hello world\n" */
    const char blob[] = "blob 12\0hello world\n";
    assert_sha1_str(blob, sizeof(blob) - 1, "3b18e512dba79e4c8300dd08aeb37f8e728b8dad");
}

static void test_oid_helpers(void) {
    gp_oid a, b, zero;
    char hex[GP_OID_HEX_SIZE];

    memset(&zero, 0, sizeof(zero));
    TEST_ASSERT(gp_oid_is_zero(&zero));

    TEST_ASSERT_OK(gp_oid_from_hex(&a, "3B18E512DBA79E4C8300DD08AEB37F8E728B8DAD"));
    TEST_ASSERT(!gp_oid_is_zero(&a));
    gp_oid_to_hex(&a, hex);
    TEST_ASSERT_STR_EQ(hex, "3b18e512dba79e4c8300dd08aeb37f8e728b8dad");

    TEST_ASSERT_OK(gp_oid_from_hex(&b, hex));
    TEST_ASSERT(gp_oid_equal(&a, &b));
    TEST_ASSERT_EQ(gp_oid_cmp(&a, &b), 0);

    /* Invalid hex rejected */
    TEST_ASSERT_EQ(gp_oid_from_hex(&b, "not-a-valid-oid"), GP_ERR_INVALID_ARG);
    TEST_ASSERT_EQ(gp_oid_from_hex(&b, "3b18e512dba79e4c8300dd08aeb37f8e728b8dad00"), GP_ERR_INVALID_ARG);
}

int main(void) {
    RUN_TEST(test_sha1_nist_vectors);
    RUN_TEST(test_git_blob_hash);
    RUN_TEST(test_oid_helpers);
    TEST_SUMMARY();
}
