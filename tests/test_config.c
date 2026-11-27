#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_config_parse_and_query(void) {
    const char *sample =
        "# Comment line\n"
        "[core]\n"
        "\trepositoryformatversion = 0\n"
        "\tfilemode = true\n"
        "\tbare = false ; inline comment\n"
        "[user]\n"
        "\tname = \"Jane Doe\"\n"
        "\temail = jane@example.com\n"
        "[remote \"origin\"]\n"
        "\turl = https://example.com/repo.git\n";
    gp_config cfg;

    gp_config_init(&cfg);
    TEST_ASSERT_OK(gp_config_parse(sample, strlen(sample), &cfg));

    TEST_ASSERT_STR_EQ(gp_config_get(&cfg, "CORE", NULL, "RepositoryFormatVersion"), "0");
    TEST_ASSERT(gp_config_get_bool(&cfg, "core", NULL, "filemode", false));
    TEST_ASSERT(!gp_config_get_bool(&cfg, "core", NULL, "bare", true));
    TEST_ASSERT_STR_EQ(gp_config_get(&cfg, "user", NULL, "name"), "Jane Doe");
    TEST_ASSERT_STR_EQ(gp_config_get(&cfg, "remote", "origin", "url"), "https://example.com/repo.git");
    TEST_ASSERT(gp_config_get(&cfg, "remote", "ORIGIN", "url") == NULL); /* subsection is case-sensitive */

    gp_config_free(&cfg);
}

static void test_config_mutate_and_save_roundtrip(void) {
    const char *path = "build/tmp_test_config/config";
    gp_config cfg, loaded;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive("build/tmp_test_config"));

    gp_config_init(&cfg);
    TEST_ASSERT_OK(gp_config_set(&cfg, "core", NULL, "bare", "false"));
    TEST_ASSERT_OK(gp_config_set(&cfg, "user", NULL, "name", "Alice"));
    TEST_ASSERT_OK(gp_config_set(&cfg, "user", NULL, "name", "Bob"));
    TEST_ASSERT_OK(gp_config_set(&cfg, "branch", "main", "remote", "origin"));
    TEST_ASSERT_OK(gp_config_save(path, &cfg));
    gp_config_free(&cfg);

    TEST_ASSERT_OK(gp_config_load(path, &loaded));
    TEST_ASSERT_STR_EQ(gp_config_get(&loaded, "user", NULL, "name"), "Bob");
    TEST_ASSERT_STR_EQ(gp_config_get(&loaded, "branch", "main", "remote"), "origin");
    TEST_ASSERT_OK(gp_config_unset(&loaded, "branch", "main", "remote"));
    TEST_ASSERT(gp_config_get(&loaded, "branch", "main", "remote") == NULL);
    gp_config_free(&loaded);

    TEST_ASSERT_OK(gp_fs_rmdir_recursive("build/tmp_test_config"));
}

int main(void) {
    RUN_TEST(test_config_parse_and_query);
    RUN_TEST(test_config_mutate_and_save_roundtrip);
    TEST_SUMMARY();
}
