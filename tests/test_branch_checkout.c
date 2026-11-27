#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_branch_tag_checkout_and_reset(void) {
    const char *dir = "build/tmp_test_branch_checkout";
    gp_repo *repo = NULL;
    gp_signature sig = { (char *)"Dev", (char *)"dev@gitport.dev", 1700000000, 0 };
    gp_oid c1, c2, tag_oid, head;
    char **list = NULL;
    size_t count = 0;
    char *cur = NULL;
    gp_buf p = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    /* Commit 1 on main */
    TEST_ASSERT_OK(gp_path_join(&p, dir, "a.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "v1\n", 3, 0644));
    TEST_ASSERT_OK(gp_add(repo, "a.txt"));
    TEST_ASSERT_OK(gp_commit(repo, "c1", &sig, &sig, &c1));

    /* Create branch feature & tag v0.1 */
    TEST_ASSERT_OK(gp_branch_create(repo, "feature", "HEAD", false));
    TEST_ASSERT_EQ(gp_branch_create(repo, "feature", "HEAD", false), GP_ERR_EXISTS);
    TEST_ASSERT_OK(gp_tag_create_lightweight(repo, "v0.1-light", "HEAD", false));
    TEST_ASSERT_OK(gp_tag_create_annotated(repo, "v0.1", "HEAD", "First release", &sig, false, &tag_oid));

    TEST_ASSERT_OK(gp_branch_list(repo, &list, &count));
    TEST_ASSERT_EQ(count, 2);
    TEST_ASSERT_STR_EQ(list[0], "feature");
    TEST_ASSERT_STR_EQ(list[1], "main");
    gp_ref_list_free(list, count);

    TEST_ASSERT_OK(gp_tag_list(repo, &list, &count));
    TEST_ASSERT_EQ(count, 2);
    gp_ref_list_free(list, count);

    /* Dirty working tree blocks checkout unless force=true */
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "dirty\n", 6, 0644));
    TEST_ASSERT_EQ(gp_checkout(repo, "feature", false), GP_ERR_DIRTY);

    /* Force checkout restores clean file and switches to feature */
    TEST_ASSERT_OK(gp_checkout(repo, "feature", true));
    TEST_ASSERT_OK(gp_branch_current(repo, &cur));
    TEST_ASSERT_STR_EQ(cur, "feature");
    free(cur);

    TEST_ASSERT_OK(gp_fs_read_file(p.data, &content));
    TEST_ASSERT_STR_EQ(content.data, "v1\n");

    /* Commit 2 on feature adds b.txt and modifies a.txt */
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "v2-feature\n", 11, 0644));
    TEST_ASSERT_OK(gp_path_join(&p, dir, "b.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "only on feature\n", 16, 0644));
    TEST_ASSERT_OK(gp_add(repo, "."));
    sig.time = 1700000100;
    TEST_ASSERT_OK(gp_commit(repo, "c2 on feature", &sig, &sig, &c2));

    /* Checkout back to main -> b.txt removed, a.txt restored to v1 */
    TEST_ASSERT_OK(gp_checkout(repo, "main", false));
    TEST_ASSERT(!gp_fs_exists(p.data));
    TEST_ASSERT_OK(gp_path_join(&p, dir, "a.txt"));
    TEST_ASSERT_OK(gp_fs_read_file(p.data, &content));
    TEST_ASSERT_STR_EQ(content.data, "v1\n");

    /* Rename feature -> feat-renamed, switch to it, hard-reset to c1 */
    TEST_ASSERT_OK(gp_branch_rename(repo, "feature", "feat-renamed", false));
    TEST_ASSERT_OK(gp_checkout(repo, "feat-renamed", false));
    TEST_ASSERT_OK(gp_reset(repo, "HEAD~1", GP_RESET_HARD));
    TEST_ASSERT_OK(gp_ref_resolve(repo, "HEAD", &head));
    TEST_ASSERT(gp_oid_equal(&head, &c1));

    /* Switch back to main and delete feat-renamed */
    TEST_ASSERT_OK(gp_checkout(repo, "main", false));
    TEST_ASSERT_EQ(gp_branch_delete(repo, "main"), GP_ERR_INVALID_ARG);
    TEST_ASSERT_OK(gp_branch_delete(repo, "feat-renamed"));
    TEST_ASSERT_OK(gp_tag_delete(repo, "v0.1-light"));

    /* Real git fsck + clean status check */
    snprintf(cmd, sizeof(cmd), "test -z \"$(git -C %s status --porcelain)\"", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full --strict --no-dangling >/dev/null 2>&1", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    gp_repo_free(repo);
    gp_buf_free(&p);
    gp_buf_free(&content);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_branch_tag_checkout_and_reset);
    TEST_SUMMARY();
}
