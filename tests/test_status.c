#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_status_states(void) {
    const char *dir = "build/tmp_test_status";
    gp_repo *repo = NULL;
    gp_status_list st;
    gp_buf p = GP_BUF_INIT;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_fs_mkdir_p(dir));

    snprintf(cmd, sizeof(cmd),
             "git init -q %s && git -C %s config user.name T && git -C %s config user.email t@e.com",
             dir, dir, dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Create .gitignore + tracked file and commit via real git */
    TEST_ASSERT_OK(gp_path_join(&p, dir, ".gitignore"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "*.tmp\n", 6, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "tracked.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "v1\n", 3, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "to_delete.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "bye\n", 4, 0644));

    snprintf(cmd, sizeof(cmd), "git -C %s add . && git -C %s commit -q -m init", dir, dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Clean repo -> 0 status entries */
    TEST_ASSERT_OK(gp_repo_open(&repo, dir));
    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(st.count, 0);
    gp_status_list_free(&st);

    /* Create untracked, ignored, workdir-modified, and workdir-deleted files */
    TEST_ASSERT_OK(gp_path_join(&p, dir, "untracked.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "new\n", 4, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "scratch.tmp"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "ignored\n", 8, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "tracked.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "v2\n", 3, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "to_delete.txt"));
    TEST_ASSERT_OK(gp_fs_remove(p.data));

    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(st.count, 3);
    TEST_ASSERT_EQ(gp_status_find(&st, "untracked.txt"), GP_STATUS_WT_NEW);
    TEST_ASSERT_EQ(gp_status_find(&st, "tracked.txt"), GP_STATUS_WT_MODIFIED);
    TEST_ASSERT_EQ(gp_status_find(&st, "to_delete.txt"), GP_STATUS_WT_DELETED);
    TEST_ASSERT_EQ(gp_status_find(&st, "scratch.tmp"), GP_STATUS_CURRENT);
    gp_status_list_free(&st);

    /* With include_ignored = true, scratch.tmp is reported */
    TEST_ASSERT_OK(gp_status(repo, true, &st));
    TEST_ASSERT_EQ(gp_status_find(&st, "scratch.tmp"), GP_STATUS_IGNORED);
    gp_status_list_free(&st);

    gp_repo_free(repo);
    gp_buf_free(&p);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_status_states);
    TEST_SUMMARY();
}
