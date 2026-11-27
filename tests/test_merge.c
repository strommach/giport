#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_merge_fast_forward_and_clean_3way(void) {
    const char *dir = "build/tmp_test_merge_clean";
    gp_repo *repo = NULL;
    gp_signature sig = { (char *)"Merger", (char *)"m@gitport.dev", 1700000000, 0 };
    gp_oid c1, c2, c3, m_oid, base_oid;
    gp_merge_status_t status;
    gp_buf p = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    /* Base commit on main */
    TEST_ASSERT_OK(gp_path_join(&p, dir, "shared.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "top\nmid1\nmid2\nbottom\n", 21, 0644));
    TEST_ASSERT_OK(gp_add(repo, "."));
    TEST_ASSERT_OK(gp_commit(repo, "base", &sig, &sig, &c1));

    /* Fast-forward test: branch ff advances by 1 commit */
    TEST_ASSERT_OK(gp_branch_create(repo, "ff", "HEAD", false));
    TEST_ASSERT_OK(gp_checkout(repo, "ff", false));
    TEST_ASSERT_OK(gp_path_join(&p, dir, "ff.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "ff\n", 3, 0644));
    TEST_ASSERT_OK(gp_add(repo, "."));
    sig.time = 1700000050;
    TEST_ASSERT_OK(gp_commit(repo, "ff commit", &sig, &sig, &c2));

    TEST_ASSERT_OK(gp_checkout(repo, "main", false));
    TEST_ASSERT_OK(gp_merge(repo, "ff", NULL, &sig, &sig, &status, &m_oid));
    TEST_ASSERT_EQ(status, GP_MERGE_FAST_FORWARD);
    TEST_ASSERT(gp_oid_equal(&m_oid, &c2));

    /* Diverge: branch feat edits top of shared.txt, main edits bottom of shared.txt */
    TEST_ASSERT_OK(gp_branch_create(repo, "feat", "HEAD", false));
    TEST_ASSERT_OK(gp_checkout(repo, "feat", false));
    TEST_ASSERT_OK(gp_path_join(&p, dir, "shared.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "TOP-FEAT\nmid1\nmid2\nbottom\n", 26, 0644));
    TEST_ASSERT_OK(gp_add(repo, "shared.txt"));
    sig.time = 1700000100;
    TEST_ASSERT_OK(gp_commit(repo, "feat edits top", &sig, &sig, &c3));

    TEST_ASSERT_OK(gp_checkout(repo, "main", false));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "top\nmid1\nmid2\nBOTTOM-MAIN\n", 26, 0644));
    TEST_ASSERT_OK(gp_add(repo, "shared.txt"));
    sig.time = 1700000150;
    TEST_ASSERT_OK(gp_commit(repo, "main edits bottom", &sig, &sig, &c1));

    /* Merge-base should be c2 */
    TEST_ASSERT_OK(gp_merge_base(repo, "main", "feat", &base_oid));
    TEST_ASSERT(gp_oid_equal(&base_oid, &c2));

    /* Clean 3-way auto-merge of non-overlapping edits in the SAME file! */
    sig.time = 1700000200;
    TEST_ASSERT_OK(gp_merge(repo, "feat", "Merge feat into main", &sig, &sig, &status, &m_oid));
    TEST_ASSERT_EQ(status, GP_MERGE_COMMITTED);

    TEST_ASSERT_OK(gp_fs_read_file(p.data, &content));
    TEST_ASSERT_STR_EQ(content.data, "TOP-FEAT\nmid1\nmid2\nBOTTOM-MAIN\n");

    /* Real git verifies 2-parent merge commit and clean working tree */
    snprintf(cmd, sizeof(cmd), "test -z \"$(git -C %s status --porcelain)\"", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full --strict >/dev/null 2>&1", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    gp_repo_free(repo);
    gp_buf_free(&p);
    gp_buf_free(&content);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

static void test_merge_conflict_markers_and_index_stages(void) {
    const char *dir = "build/tmp_test_merge_conflict";
    gp_repo *repo = NULL;
    gp_signature sig = { (char *)"Merger", (char *)"m@gitport.dev", 1700000000, 0 };
    gp_merge_status_t status;
    gp_status_list st;
    gp_index idx;
    gp_buf p = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    TEST_ASSERT_OK(gp_path_join(&p, dir, "conflict.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "line1\noriginal\nline3\n", 21, 0644));
    TEST_ASSERT_OK(gp_add(repo, "."));
    TEST_ASSERT_OK(gp_commit(repo, "base", &sig, &sig, NULL));

    TEST_ASSERT_OK(gp_branch_create(repo, "theirs", "HEAD", false));
    TEST_ASSERT_OK(gp_checkout(repo, "theirs", false));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "line1\ntheir-change\nline3\n", 25, 0644));
    TEST_ASSERT_OK(gp_add(repo, "."));
    sig.time = 1700000100;
    TEST_ASSERT_OK(gp_commit(repo, "theirs edit", &sig, &sig, NULL));

    TEST_ASSERT_OK(gp_checkout(repo, "main", false));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "line1\nour-change\nline3\n", 23, 0644));
    TEST_ASSERT_OK(gp_add(repo, "."));
    sig.time = 1700000200;
    TEST_ASSERT_OK(gp_commit(repo, "ours edit", &sig, &sig, NULL));

    /* Conflicting merge returns GP_ERR_CONFLICT + markers + stages 1/2/3 */
    TEST_ASSERT_EQ(gp_merge(repo, "theirs", NULL, &sig, &sig, &status, NULL), GP_ERR_CONFLICT);
    TEST_ASSERT_EQ(status, GP_MERGE_CONFLICT);

    TEST_ASSERT_OK(gp_fs_read_file(p.data, &content));
    TEST_ASSERT(strstr(content.data, "<<<<<<< HEAD\nour-change\n=======\ntheir-change\n>>>>>>> theirs\n") != NULL);

    TEST_ASSERT_OK(gp_index_read(repo, &idx));
    TEST_ASSERT(gp_index_has_conflicts(&idx));
    TEST_ASSERT(gp_index_find(&idx, "conflict.txt", 1) != NULL);
    TEST_ASSERT(gp_index_find(&idx, "conflict.txt", 2) != NULL);
    TEST_ASSERT(gp_index_find(&idx, "conflict.txt", 3) != NULL);
    gp_index_free(&idx);

    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(gp_status_find(&st, "conflict.txt"), GP_STATUS_CONFLICTED);
    gp_status_list_free(&st);

    gp_repo_free(repo);
    gp_buf_free(&p);
    gp_buf_free(&content);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_merge_fast_forward_and_clean_3way);
    RUN_TEST(test_merge_conflict_markers_and_index_stages);
    TEST_SUMMARY();
}
