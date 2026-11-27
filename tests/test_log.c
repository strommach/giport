#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_log_linear_and_limit(void) {
    const char *dir = "build/tmp_test_log";
    gp_repo *repo = NULL;
    gp_signature sig = { (char *)"Author", (char *)"a@b.c", 1700000000, 0 };
    gp_oid c1, c2, c3;
    gp_log_list log;
    gp_buf p = GP_BUF_INIT;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "f.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "1\n", 2, 0644));
    TEST_ASSERT_OK(gp_add(repo, "f.txt"));
    TEST_ASSERT_OK(gp_commit(repo, "commit 1", &sig, &sig, &c1));

    sig.time = 1700000100;
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "2\n", 2, 0644));
    TEST_ASSERT_OK(gp_add(repo, "f.txt"));
    TEST_ASSERT_OK(gp_commit(repo, "commit 2", &sig, &sig, &c2));

    sig.time = 1700000200;
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "3\n", 2, 0644));
    TEST_ASSERT_OK(gp_add(repo, "f.txt"));
    TEST_ASSERT_OK(gp_commit(repo, "commit 3", &sig, &sig, &c3));

    /* Full history */
    TEST_ASSERT_OK(gp_log(repo, "HEAD", 0, &log));
    TEST_ASSERT_EQ(log.count, 3);
    TEST_ASSERT(gp_oid_equal(&log.entries[0].oid, &c3));
    TEST_ASSERT_STR_EQ(log.entries[0].commit.message, "commit 3\n");
    TEST_ASSERT(gp_oid_equal(&log.entries[1].oid, &c2));
    TEST_ASSERT(gp_oid_equal(&log.entries[2].oid, &c1));
    gp_log_list_free(&log);

    /* Limited history */
    TEST_ASSERT_OK(gp_log(repo, NULL, 2, &log));
    TEST_ASSERT_EQ(log.count, 2);
    TEST_ASSERT(gp_oid_equal(&log.entries[0].oid, &c3));
    TEST_ASSERT(gp_oid_equal(&log.entries[1].oid, &c2));
    gp_log_list_free(&log);

    gp_repo_free(repo);
    gp_buf_free(&p);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

static void test_log_gitport_self_history(void) {
    gp_repo *repo = NULL;
    gp_log_list log;

    TEST_ASSERT_OK(gp_repo_open(&repo, "."));
    TEST_ASSERT_OK(gp_log(repo, "HEAD", 0, &log));
    TEST_ASSERT(log.count >= 10);
    /* Oldest commit should be our initial commit */
    TEST_ASSERT_STR_EQ(log.entries[log.count - 1].commit.message, "initial commit\n");
    gp_log_list_free(&log);
    gp_repo_free(repo);
}

int main(void) {
    RUN_TEST(test_log_linear_and_limit);
    RUN_TEST(test_log_gitport_self_history);
    TEST_SUMMARY();
}
