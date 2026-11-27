#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_end_to_end_init_add_status_commit(void) {
    const char *dir = "build/tmp_test_ops_basic";
    gp_repo *repo = NULL;
    gp_status_list st;
    gp_oid c1, c2, head;
    gp_signature sig = { (char *)"Jane Doe", (char *)"jane@example.com", 1700000000, -360 };
    gp_buf p = GP_BUF_INIT;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    /* Write files and .gitignore */
    TEST_ASSERT_OK(gp_path_join(&p, dir, ".gitignore"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "*.bak\n", 6, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "README.md"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "# Demo\n", 7, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "src/app.c"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "int main(void){return 0;}\n", 26, 0644));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "notes.bak"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "ignored\n", 8, 0644));

    /* Stage everything with "." */
    TEST_ASSERT_OK(gp_add(repo, "."));

    /* Status should show 3 newly staged files and 0 untracked */
    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(st.count, 3);
    TEST_ASSERT_EQ(gp_status_find(&st, ".gitignore"), GP_STATUS_INDEX_NEW);
    TEST_ASSERT_EQ(gp_status_find(&st, "README.md"), GP_STATUS_INDEX_NEW);
    TEST_ASSERT_EQ(gp_status_find(&st, "src/app.c"), GP_STATUS_INDEX_NEW);
    gp_status_list_free(&st);

    /* Initial commit */
    TEST_ASSERT_OK(gp_commit(repo, "feat: initial commit", &sig, &sig, &c1));
    TEST_ASSERT_OK(gp_ref_resolve(repo, "HEAD", &head));
    TEST_ASSERT(gp_oid_equal(&head, &c1));

    /* Status is now completely clean */
    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(st.count, 0);
    gp_status_list_free(&st);

    /* Modify README.md, remove src/app.c, commit again */
    TEST_ASSERT_OK(gp_path_join(&p, dir, "README.md"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "# Demo v2\n", 10, 0644));
    TEST_ASSERT_OK(gp_add(repo, "README.md"));
    TEST_ASSERT_OK(gp_remove(repo, "src/app.c", true));

    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(gp_status_find(&st, "README.md"), GP_STATUS_INDEX_MODIFIED);
    TEST_ASSERT_EQ(gp_status_find(&st, "src/app.c"), GP_STATUS_INDEX_DELETED);
    gp_status_list_free(&st);

    sig.time = 1700000100;
    TEST_ASSERT_OK(gp_commit(repo, "chore: update README and remove app.c", &sig, &sig, &c2));

    TEST_ASSERT_OK(gp_ref_dwim(repo, "HEAD~1", &head));
    TEST_ASSERT(gp_oid_equal(&head, &c1));

    /* Verify real git CLI sees a 100% clean, valid repository with 2 commits! */
    snprintf(cmd, sizeof(cmd), "test -z \"$(git -C %s status --porcelain)\"", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full --strict >/dev/null 2>&1", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "test \"$(git -C %s rev-list --count HEAD)\" = \"2\"", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    gp_repo_free(repo);
    gp_buf_free(&p);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_end_to_end_init_add_status_commit);
    TEST_SUMMARY();
}
