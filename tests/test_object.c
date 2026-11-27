#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_tree_sorting_and_roundtrip(void) {
    gp_oid oid1, oid2, oid3;
    gp_tree_entry entries[3];
    gp_tree in_tree, out_tree;
    uint8_t *data = NULL;
    size_t size = 0;

    TEST_ASSERT_OK(gp_oid_from_hex(&oid1, "1111111111111111111111111111111111111111"));
    TEST_ASSERT_OK(gp_oid_from_hex(&oid2, "2222222222222222222222222222222222222222"));
    TEST_ASSERT_OK(gp_oid_from_hex(&oid3, "3333333333333333333333333333333333333333"));

    /*
     * Git's special directory sort order:
     *   "foo-bar" (file, '-'=0x2D) MUST sort BEFORE "foo" (dir, virtual '/'=0x2F),
     *   and "foo.txt" (file, '.'=0x2E) ALSO sorts BEFORE "foo" (dir, '/'=0x2F)!
     */
    entries[0].mode = GP_MODE_TREE; entries[0].name = (char *)"foo";     entries[0].oid = oid1;
    entries[1].mode = GP_MODE_BLOB; entries[1].name = (char *)"foo.txt"; entries[1].oid = oid2;
    entries[2].mode = GP_MODE_BLOB; entries[2].name = (char *)"foo-bar"; entries[2].oid = oid3;

    in_tree.entries = entries;
    in_tree.count = 3;

    TEST_ASSERT_OK(gp_tree_serialize(&in_tree, &data, &size));
    TEST_ASSERT_OK(gp_tree_parse(data, size, &out_tree));
    free(data);

    TEST_ASSERT_EQ(out_tree.count, 3);
    TEST_ASSERT_STR_EQ(out_tree.entries[0].name, "foo-bar");
    TEST_ASSERT_STR_EQ(out_tree.entries[1].name, "foo.txt");
    TEST_ASSERT_STR_EQ(out_tree.entries[2].name, "foo");
    TEST_ASSERT_EQ(out_tree.entries[2].mode, GP_MODE_TREE);
    TEST_ASSERT(gp_oid_equal(&out_tree.entries[2].oid, &oid1));

    TEST_ASSERT(gp_tree_find(&out_tree, "foo.txt") != NULL);
    TEST_ASSERT(gp_tree_find(&out_tree, "nonexistent") == NULL);

    gp_tree_free(&out_tree);
}

static void test_commit_and_tag_roundtrip(void) {
    gp_commit_obj c_in, c_out;
    gp_tag_obj t_in, t_out;
    gp_oid tree_oid, parent_oid, commit_oid;
    uint8_t *data = NULL;
    size_t size = 0;

    TEST_ASSERT_OK(gp_oid_from_hex(&tree_oid,   "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"));
    TEST_ASSERT_OK(gp_oid_from_hex(&parent_oid, "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"));
    TEST_ASSERT_OK(gp_oid_from_hex(&commit_oid, "cccccccccccccccccccccccccccccccccccccccc"));

    memset(&c_in, 0, sizeof(c_in));
    c_in.tree = tree_oid;
    c_in.parents = &parent_oid;
    c_in.parent_count = 1;
    c_in.author.name = (char *)"Jane Doe";
    c_in.author.email = (char *)"jane@example.com";
    c_in.author.time = 1700000000;
    c_in.author.tz_offset_minutes = -360;
    c_in.committer = c_in.author;
    c_in.message = (char *)"feat: initial commit\n\nBody line.\n";

    TEST_ASSERT_OK(gp_commit_serialize(&c_in, &data, &size));
    TEST_ASSERT_OK(gp_commit_parse(data, size, &c_out));
    free(data);

    TEST_ASSERT(gp_oid_equal(&c_out.tree, &tree_oid));
    TEST_ASSERT_EQ(c_out.parent_count, 1);
    TEST_ASSERT(gp_oid_equal(&c_out.parents[0], &parent_oid));
    TEST_ASSERT_STR_EQ(c_out.author.name, "Jane Doe");
    TEST_ASSERT_STR_EQ(c_out.author.email, "jane@example.com");
    TEST_ASSERT_EQ(c_out.author.time, 1700000000);
    TEST_ASSERT_EQ(c_out.author.tz_offset_minutes, -360);
    TEST_ASSERT_STR_EQ(c_out.message, "feat: initial commit\n\nBody line.\n");
    gp_commit_free(&c_out);

    memset(&t_in, 0, sizeof(t_in));
    t_in.target = commit_oid;
    t_in.target_type = GP_OBJ_COMMIT;
    t_in.name = (char *)"v1.0.0";
    t_in.has_tagger = true;
    t_in.tagger.name = (char *)"Jane Doe";
    t_in.tagger.email = (char *)"jane@example.com";
    t_in.tagger.time = 1700000100;
    t_in.tagger.tz_offset_minutes = 120;
    t_in.message = (char *)"Release v1.0.0\n";

    TEST_ASSERT_OK(gp_tag_serialize(&t_in, &data, &size));
    TEST_ASSERT_OK(gp_tag_parse(data, size, &t_out));
    free(data);

    TEST_ASSERT(gp_oid_equal(&t_out.target, &commit_oid));
    TEST_ASSERT_EQ(t_out.target_type, GP_OBJ_COMMIT);
    TEST_ASSERT_STR_EQ(t_out.name, "v1.0.0");
    TEST_ASSERT(t_out.has_tagger);
    TEST_ASSERT_EQ(t_out.tagger.tz_offset_minutes, 120);
    TEST_ASSERT_STR_EQ(t_out.message, "Release v1.0.0\n");
    gp_tag_free(&t_out);
}

static void test_full_object_graph_git_fsck_interop(void) {
    const char *repo_dir = "build/tmp_test_obj_git";
    const char *objects_dir = "build/tmp_test_obj_git/.git/objects";
    gp_oid blob_oid, sub_tree_oid, root_tree_oid, commit_oid, tag_oid;
    gp_tree_entry sub_entries[1];
    gp_tree_entry root_entries[2];
    gp_tree tree;
    gp_commit_obj commit;
    gp_tag_obj tag;
    uint8_t *buf = NULL;
    size_t len = 0;
    char hex[GP_OID_HEX_SIZE];
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(repo_dir));
    TEST_ASSERT_OK(gp_fs_mkdir_p(repo_dir));

    snprintf(cmd, sizeof(cmd), "git init -q %s", repo_dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* 1. Write blob */
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_BLOB, "hello\n", 6, &blob_oid));

    /* 2. Write subtree ("dir/file.txt") */
    sub_entries[0].mode = GP_MODE_BLOB;
    sub_entries[0].name = (char *)"file.txt";
    sub_entries[0].oid = blob_oid;
    tree.entries = sub_entries;
    tree.count = 1;
    TEST_ASSERT_OK(gp_tree_serialize(&tree, &buf, &len));
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_TREE, buf, len, &sub_tree_oid));
    free(buf);

    /* 3. Write root tree with tricky sort order ("foo" dir + "foo-file" blob) */
    root_entries[0].mode = GP_MODE_TREE;
    root_entries[0].name = (char *)"foo";
    root_entries[0].oid = sub_tree_oid;
    root_entries[1].mode = GP_MODE_BLOB;
    root_entries[1].name = (char *)"foo-file";
    root_entries[1].oid = blob_oid;
    tree.entries = root_entries;
    tree.count = 2;
    TEST_ASSERT_OK(gp_tree_serialize(&tree, &buf, &len));
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_TREE, buf, len, &root_tree_oid));
    free(buf);

    /* 4. Write commit */
    memset(&commit, 0, sizeof(commit));
    commit.tree = root_tree_oid;
    commit.author.name = (char *)"Gitport Tester";
    commit.author.email = (char *)"test@gitport.dev";
    commit.author.time = 1700000000;
    commit.author.tz_offset_minutes = 0;
    commit.committer = commit.author;
    commit.message = (char *)"initial commit from gitport\n";
    TEST_ASSERT_OK(gp_commit_serialize(&commit, &buf, &len));
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_COMMIT, buf, len, &commit_oid));
    free(buf);

    /* 5. Write annotated tag */
    memset(&tag, 0, sizeof(tag));
    tag.target = commit_oid;
    tag.target_type = GP_OBJ_COMMIT;
    tag.name = (char *)"v0.1.0";
    tag.has_tagger = true;
    tag.tagger = commit.author;
    tag.message = (char *)"Tag created by gitport\n";
    TEST_ASSERT_OK(gp_tag_serialize(&tag, &buf, &len));
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_TAG, buf, len, &tag_oid));
    free(buf);

    /* Verify every object with real `git cat-file -p` and `git fsck --full --strict` */
    gp_oid_to_hex(&tag_oid, hex);
    snprintf(cmd, sizeof(cmd), "git -C %s cat-file -p %s >/dev/null", repo_dir, hex);
    TEST_ASSERT_EQ(system(cmd), 0);

    gp_oid_to_hex(&commit_oid, hex);
    snprintf(cmd, sizeof(cmd), "git -C %s cat-file -p %s >/dev/null", repo_dir, hex);
    TEST_ASSERT_EQ(system(cmd), 0);

    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full --strict --no-dangling >/dev/null 2>&1", repo_dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(repo_dir));
}

int main(void) {
    RUN_TEST(test_tree_sorting_and_roundtrip);
    RUN_TEST(test_commit_and_tag_roundtrip);
    RUN_TEST(test_full_object_graph_git_fsck_interop);
    TEST_SUMMARY();
}
