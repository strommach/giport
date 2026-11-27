#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_packfile_gc_and_delta_reconstruction(void) {
    const char *dir = "build/tmp_test_pack";
    gp_repo *repo = NULL;
    gp_oid head_oid, parent_oid;
    gp_raw_object raw;
    gp_commit_obj commit;
    gp_tree tree;
    const gp_tree_entry *ent;
    gp_buf file_path = GP_BUF_INIT;
    gp_buf big = GP_BUF_INIT;
    char cmd[1024];
    int i;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_fs_mkdir_p(dir));

    /* Create a real git repo with 3 commits editing a 4KB file so git gc creates OFS_DELTA entries */
    snprintf(cmd, sizeof(cmd),
             "git init -q %s && git -C %s config user.name Tester && git -C %s config user.email t@e.com",
             dir, dir, dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    TEST_ASSERT_OK(gp_path_join(&file_path, dir, "data.txt"));
    for (i = 0; i < 100; i++) {
        TEST_ASSERT_OK(gp_buf_printf(&big, "line %03d: the quick brown fox jumps over the lazy dog\n", i));
    }

    /* Commit 1 */
    TEST_ASSERT_OK(gp_fs_write_file(file_path.data, big.data, big.len, 0644));
    snprintf(cmd, sizeof(cmd), "git -C %s add data.txt && git -C %s commit -q -m 'commit 1'", dir, dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Commit 2 (small edit -> delta compressed against commit 1) */
    TEST_ASSERT_OK(gp_buf_puts(&big, "extra line for commit 2\n"));
    TEST_ASSERT_OK(gp_fs_write_file(file_path.data, big.data, big.len, 0644));
    snprintf(cmd, sizeof(cmd), "git -C %s add data.txt && git -C %s commit -q -m 'commit 2'", dir, dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Commit 3 (another small edit -> chained delta!) */
    TEST_ASSERT_OK(gp_buf_puts(&big, "final line for commit 3\n"));
    TEST_ASSERT_OK(gp_fs_write_file(file_path.data, big.data, big.len, 0644));
    snprintf(cmd, sizeof(cmd), "git -C %s add data.txt && git -C %s commit -q -m 'commit 3'", dir, dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Pack everything and remove all loose objects */
    snprintf(cmd, sizeof(cmd), "git -C %s gc --aggressive --prune=now -q", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Now read everything purely from packfiles using gitport! */
    TEST_ASSERT_OK(gp_repo_open(&repo, dir));
    TEST_ASSERT_OK(gp_ref_resolve(repo, "HEAD", &head_oid));
    TEST_ASSERT(gp_odb_exists(gp_repo_objects_dir(repo), &head_oid));

    /* Read HEAD commit from packfile */
    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &head_oid, &raw));
    TEST_ASSERT_EQ(raw.type, GP_OBJ_COMMIT);
    TEST_ASSERT_OK(gp_commit_parse(raw.data, raw.size, &commit));
    gp_raw_object_free(&raw);
    TEST_ASSERT_STR_EQ(commit.message, "commit 3\n");

    /* Read root tree and blob from packfile and verify exact contents */
    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &commit.tree, &raw));
    TEST_ASSERT_EQ(raw.type, GP_OBJ_TREE);
    TEST_ASSERT_OK(gp_tree_parse(raw.data, raw.size, &tree));
    gp_raw_object_free(&raw);

    ent = gp_tree_find(&tree, "data.txt");
    TEST_ASSERT(ent != NULL);
    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &ent->oid, &raw));
    TEST_ASSERT_EQ(raw.type, GP_OBJ_BLOB);
    TEST_ASSERT_EQ(raw.size, big.len);
    TEST_ASSERT_MEM_EQ(raw.data, big.data, big.len);
    gp_raw_object_free(&raw);
    gp_tree_free(&tree);
    gp_commit_free(&commit);

    /* Walk HEAD~2 through packed commits + delta-compressed objects */
    TEST_ASSERT_OK(gp_ref_dwim(repo, "HEAD~2", &parent_oid));
    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &parent_oid, &raw));
    TEST_ASSERT_EQ(raw.type, GP_OBJ_COMMIT);
    TEST_ASSERT_OK(gp_commit_parse(raw.data, raw.size, &commit));
    gp_raw_object_free(&raw);
    TEST_ASSERT_STR_EQ(commit.message, "commit 1\n");
    gp_commit_free(&commit);

    gp_repo_free(repo);
    gp_buf_free(&file_path);
    gp_buf_free(&big);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

static void test_read_gitport_own_repo_head(void) {
    gp_repo *repo = NULL;
    gp_oid head_oid;
    gp_raw_object raw;
    gp_commit_obj commit;

    TEST_ASSERT_OK(gp_repo_open(&repo, "."));
    TEST_ASSERT_OK(gp_ref_resolve(repo, "HEAD", &head_oid));
    TEST_ASSERT_OK(gp_odb_read(gp_repo_objects_dir(repo), &head_oid, &raw));
    TEST_ASSERT_EQ(raw.type, GP_OBJ_COMMIT);
    TEST_ASSERT_OK(gp_commit_parse(raw.data, raw.size, &commit));
    TEST_ASSERT(commit.message != NULL && strlen(commit.message) > 0);
    gp_raw_object_free(&raw);
    gp_commit_free(&commit);
    gp_repo_free(repo);
}

int main(void) {
    RUN_TEST(test_packfile_gc_and_delta_reconstruction);
    RUN_TEST(test_read_gitport_own_repo_head);
    TEST_SUMMARY();
}
