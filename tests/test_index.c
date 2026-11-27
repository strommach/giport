#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_index_roundtrip_and_git_interop(void) {
    const char *dir = "build/tmp_test_index";
    gp_repo *repo = NULL;
    gp_index idx, loaded, from_tree;
    gp_index_entry e;
    gp_oid b1, b2, tree_oid;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    TEST_ASSERT_OK(gp_odb_write(gp_repo_objects_dir(repo), GP_OBJ_BLOB, "hello\n", 6, &b1));
    TEST_ASSERT_OK(gp_odb_write(gp_repo_objects_dir(repo), GP_OBJ_BLOB, "nested\n", 7, &b2));

    gp_index_init(&idx);
    memset(&e, 0, sizeof(e));
    e.mode = GP_MODE_BLOB; e.oid = b2; e.file_size = 7; e.path = (char *)"src/nested.txt";
    TEST_ASSERT_OK(gp_index_add_entry(&idx, &e));

    memset(&e, 0, sizeof(e));
    e.mode = GP_MODE_BLOB; e.oid = b1; e.file_size = 6; e.path = (char *)"README.md";
    TEST_ASSERT_OK(gp_index_add_entry(&idx, &e));

    /* Entries are canonically sorted */
    TEST_ASSERT_EQ(idx.count, 2);
    TEST_ASSERT_STR_EQ(idx.entries[0].path, "README.md");
    TEST_ASSERT_STR_EQ(idx.entries[1].path, "src/nested.txt");

    /* Write index & read back */
    TEST_ASSERT_OK(gp_index_write(repo, &idx));
    TEST_ASSERT_OK(gp_index_read(repo, &loaded));
    TEST_ASSERT_EQ(loaded.count, 2);
    TEST_ASSERT_STR_EQ(loaded.entries[0].path, "README.md");
    TEST_ASSERT(gp_oid_equal(&loaded.entries[0].oid, &b1));
    TEST_ASSERT_STR_EQ(loaded.entries[1].path, "src/nested.txt");
    TEST_ASSERT(gp_oid_equal(&loaded.entries[1].oid, &b2));

    /* Build tree from index and read it back into a fresh index */
    TEST_ASSERT_OK(gp_index_write_tree(repo, &loaded, &tree_oid));
    gp_index_init(&from_tree);
    TEST_ASSERT_OK(gp_index_read_tree(repo, &tree_oid, &from_tree));
    TEST_ASSERT_EQ(from_tree.count, 2);
    TEST_ASSERT_STR_EQ(from_tree.entries[1].path, "src/nested.txt");

    /* Verify real git CLI accepts our .git/index and tree! */
    snprintf(cmd, sizeof(cmd), "git -C %s ls-files --stage >/dev/null", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full --no-dangling >/dev/null 2>&1", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    gp_index_free(&idx);
    gp_index_free(&loaded);
    gp_index_free(&from_tree);
    gp_repo_free(repo);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_index_roundtrip_and_git_interop);
    TEST_SUMMARY();
}
