#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_repo_init_and_git_interop(void) {
    const char *dir = "build/tmp_test_repo_normal";
    gp_repo *repo = NULL;
    gp_config cfg;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));
    TEST_ASSERT(!gp_repo_is_bare(repo));
    TEST_ASSERT(gp_repo_workdir(repo) != NULL);
    TEST_ASSERT(gp_fs_is_dir(gp_repo_git_dir(repo)));
    TEST_ASSERT(gp_fs_is_dir(gp_repo_objects_dir(repo)));

    TEST_ASSERT_OK(gp_repo_load_config(repo, &cfg));
    TEST_ASSERT(!gp_config_get_bool(&cfg, "core", NULL, "bare", true));
    TEST_ASSERT_STR_EQ(gp_config_get(&cfg, "core", NULL, "repositoryformatversion"), "0");
    gp_config_free(&cfg);
    gp_repo_free(repo);

    /* Real git CLI accepts the repository initialized by gitport */
    snprintf(cmd, sizeof(cmd), "git -C %s status --porcelain >/dev/null", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full >/dev/null 2>&1", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Re-open and discover from a nested subdirectory */
    {
        gp_buf nested = GP_BUF_INIT;
        TEST_ASSERT_OK(gp_path_join(&nested, dir, "a/b/c"));
        TEST_ASSERT_OK(gp_fs_mkdir_p(nested.data));

        TEST_ASSERT_OK(gp_repo_open(&repo, dir));
        TEST_ASSERT(!gp_repo_is_bare(repo));
        gp_repo_free(repo);

        TEST_ASSERT_OK(gp_repo_discover(&repo, nested.data));
        TEST_ASSERT(!gp_repo_is_bare(repo));
        gp_repo_free(repo);
        gp_buf_free(&nested);
    }

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

static void test_repo_init_bare(void) {
    const char *dir = "build/tmp_test_repo_bare.git";
    gp_repo *repo = NULL;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, true));
    TEST_ASSERT(gp_repo_is_bare(repo));
    TEST_ASSERT(gp_repo_workdir(repo) == NULL);
    gp_repo_free(repo);

    TEST_ASSERT_OK(gp_repo_open(&repo, dir));
    TEST_ASSERT(gp_repo_is_bare(repo));
    gp_repo_free(repo);

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

static void test_repo_open_self(void) {
    /* Discover gitport's own repository from tests/ */
    gp_repo *repo = NULL;
    TEST_ASSERT_OK(gp_repo_discover(&repo, "tests"));
    TEST_ASSERT(!gp_repo_is_bare(repo));
    TEST_ASSERT(gp_fs_is_dir(gp_repo_git_dir(repo)));
    gp_repo_free(repo);
}

int main(void) {
    RUN_TEST(test_repo_init_and_git_interop);
    RUN_TEST(test_repo_init_bare);
    RUN_TEST(test_repo_open_self);
    TEST_SUMMARY();
}
