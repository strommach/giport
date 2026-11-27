#include "internal/buf.h"
#include "test_framework.h"

static void test_buf_basic(void) {
    gp_buf b = GP_BUF_INIT;
    TEST_ASSERT_OK(gp_buf_puts(&b, "hello"));
    TEST_ASSERT_OK(gp_buf_putc(&b, ' '));
    TEST_ASSERT_OK(gp_buf_printf(&b, "world %d", 42));
    TEST_ASSERT_STR_EQ(b.data, "hello world 42");
    TEST_ASSERT_EQ(b.len, 14);

    gp_buf_clear(&b);
    TEST_ASSERT_EQ(b.len, 0);
    TEST_ASSERT_STR_EQ(b.data, "");

    /* Binary data with embedded NUL */
    TEST_ASSERT_OK(gp_buf_put(&b, "a\0b", 3));
    TEST_ASSERT_EQ(b.len, 3);
    TEST_ASSERT_MEM_EQ(b.data, "a\0b", 3);

    size_t len = 0;
    char *detached = gp_buf_detach(&b, &len);
    TEST_ASSERT(detached != NULL);
    TEST_ASSERT_EQ(len, 3);
    TEST_ASSERT(b.data == NULL);
    free(detached);
}

static void test_path_helpers(void) {
    gp_buf p = GP_BUF_INIT;

    TEST_ASSERT_OK(gp_path_join(&p, "/foo/bar/", "/baz.txt"));
    TEST_ASSERT_STR_EQ(p.data, "/foo/bar/baz.txt");

    TEST_ASSERT_OK(gp_path_join(&p, "/", "etc"));
    TEST_ASSERT_STR_EQ(p.data, "/etc");

    TEST_ASSERT_OK(gp_path_normalize(&p, "/a/b/../c/./d//e/.."));
    TEST_ASSERT_STR_EQ(p.data, "/a/c/d");

    TEST_ASSERT_OK(gp_path_normalize(&p, "a/b/../../.."));
    TEST_ASSERT_STR_EQ(p.data, "..");

    TEST_ASSERT_OK(gp_path_normalize(&p, "foo\\bar\\..\\baz"));
    TEST_ASSERT_STR_EQ(p.data, "foo/baz");

    TEST_ASSERT_OK(gp_path_dirname(&p, "/a/b/c.txt"));
    TEST_ASSERT_STR_EQ(p.data, "/a/b");

    TEST_ASSERT_OK(gp_path_dirname(&p, "file.txt"));
    TEST_ASSERT_STR_EQ(p.data, ".");

    TEST_ASSERT_STR_EQ(gp_path_basename("/a/b/c.txt"), "c.txt");
    TEST_ASSERT_STR_EQ(gp_path_basename("file.txt"), "file.txt");

    gp_buf_free(&p);
}

int main(void) {
    RUN_TEST(test_buf_basic);
    RUN_TEST(test_path_helpers);
    TEST_SUMMARY();
}
