#include "internal/ignore.h"
#include "test_framework.h"

static void test_gitignore_rules(void) {
    const char *rules =
        "# Build artifacts\n"
        "build/\n"
        "*.o\n"
        "*.log\n"
        "!important.log\n"
        "/root_only.txt\n"
        "docs/**/*.tmp\n";
    gp_ignore_list list;

    gp_ignore_init(&list);
    TEST_ASSERT_OK(gp_ignore_add_text(&list, rules, strlen(rules)));

    TEST_ASSERT(gp_ignore_match(&list, ".git", true));
    TEST_ASSERT(gp_ignore_match(&list, ".git/HEAD", false));

    TEST_ASSERT(gp_ignore_match(&list, "build", true));
    TEST_ASSERT(gp_ignore_match(&list, "build/app.o", false));
    TEST_ASSERT(!gp_ignore_match(&list, "build", false)); /* dir_only */

    TEST_ASSERT(gp_ignore_match(&list, "src/main.o", false));
    TEST_ASSERT(gp_ignore_match(&list, "debug.log", false));
    TEST_ASSERT(!gp_ignore_match(&list, "important.log", false)); /* negated */

    TEST_ASSERT(gp_ignore_match(&list, "root_only.txt", false));
    TEST_ASSERT(!gp_ignore_match(&list, "sub/root_only.txt", false)); /* anchored */

    TEST_ASSERT(gp_ignore_match(&list, "docs/a/b/draft.tmp", false));
    TEST_ASSERT(!gp_ignore_match(&list, "src/main.c", false));

    gp_ignore_free(&list);
}

int main(void) {
    RUN_TEST(test_gitignore_rules);
    TEST_SUMMARY();
}
