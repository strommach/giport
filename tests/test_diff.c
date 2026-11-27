#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_myers_line_diff(void) {
    const char *old_s = "alpha\nbeta\ngamma\ndelta\n";
    const char *new_s = "alpha\nBETA\ngamma\nepsilon\ndelta\n";
    gp_diff_line *lines = NULL;
    size_t count = 0;
    size_t i, adds = 0, dels = 0, ctx = 0;

    TEST_ASSERT_OK(gp_diff_buffers(old_s, strlen(old_s), new_s, strlen(new_s), &lines, &count));
    for (i = 0; i < count; i++) {
        if (lines[i].origin == GP_DIFF_LINE_ADDITION) adds++;
        else if (lines[i].origin == GP_DIFF_LINE_DELETION) dels++;
        else ctx++;
    }
    TEST_ASSERT_EQ(ctx, 3);  /* alpha, gamma, delta */
    TEST_ASSERT_EQ(dels, 1); /* beta */
    TEST_ASSERT_EQ(adds, 2); /* BETA, epsilon */
    gp_diff_lines_free(lines, count);
}

static void test_repo_diffs_and_unified_format(void) {
    const char *dir = "build/tmp_test_diff";
    gp_repo *repo = NULL;
    gp_signature sig = { (char *)"Tester", (char *)"t@e.com", 1700000000, 0 };
    gp_oid c1, c2;
    gp_raw_object raw;
    gp_commit_obj cm1, cm2;
    gp_diff diff;
    char *unified = NULL;
    gp_buf p = GP_BUF_INIT;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    /* Commit 1 */
    TEST_ASSERT_OK(gp_path_join(&p, dir, "code.c"));
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "line 1\nline 2\nline 3\n", 21, 0644));
    TEST_ASSERT_OK(gp_add(repo, "code.c"));
    TEST_ASSERT_OK(gp_commit(repo, "c1", &sig, &sig, &c1));

    /* Modify in workdir -> test index-to-workdir diff */
    TEST_ASSERT_OK(gp_fs_write_file(p.data, "line 1\nline TWO\nline 3\nline 4\n", 30, 0644));
    TEST_ASSERT_OK(gp_diff_index_to_workdir(repo, &diff));
    TEST_ASSERT_EQ(diff.count, 1);
    TEST_ASSERT_STR_EQ(diff.files[0].path, "code.c");
    TEST_ASSERT_EQ(diff.files[0].type, GP_DELTA_MODIFIED);

    TEST_ASSERT_OK(gp_diff_format_unified(&diff, 3, &unified));
    TEST_ASSERT(strstr(unified, "--- a/code.c") != NULL);
    TEST_ASSERT(strstr(unified, "+++ b/code.c") != NULL);
    TEST_ASSERT(strstr(unified, "-line 2\n") != NULL);
    TEST_ASSERT(strstr(unified, "+line TWO\n") != NULL);
    TEST_ASSERT(strstr(unified, "+line 4\n") != NULL);
    free(unified);
    gp_diff_free(&diff);

    /* Stage -> test head-to-index diff */
    TEST_ASSERT_OK(gp_add(repo, "code.c"));
    TEST_ASSERT_OK(gp_diff_head_to_index(repo, &diff));
    TEST_ASSERT_EQ(diff.count, 1);
    gp_diff_free(&diff);

    /* Commit 2 -> test tree-to-tree diff */
    sig.time = 1700000100;
    TEST_ASSERT_OK(gp_commit(repo, "c2", &sig, &sig, &c2));

    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &c1, &raw));
    TEST_ASSERT_OK(gp_commit_parse(raw.data, raw.size, &cm1));
    gp_raw_object_free(&raw);

    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &c2, &raw));
    TEST_ASSERT_OK(gp_commit_parse(raw.data, raw.size, &cm2));
    gp_raw_object_free(&raw);

    TEST_ASSERT_OK(gp_diff_trees(repo, &cm1.tree, &cm2.tree, &diff));
    TEST_ASSERT_EQ(diff.count, 1);
    TEST_ASSERT_EQ(diff.files[0].type, GP_DELTA_MODIFIED);
    gp_diff_free(&diff);

    gp_commit_free(&cm1);
    gp_commit_free(&cm2);
    gp_repo_free(repo);
    gp_buf_free(&p);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_myers_line_diff);
    RUN_TEST(test_repo_diffs_and_unified_format);
    TEST_SUMMARY();
}
