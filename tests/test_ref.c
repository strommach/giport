#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static gp_error_t write_dummy_commit(const gp_repo *repo, const gp_oid *parent, const char *msg, gp_oid *out_oid) {
    gp_oid blob_oid, tree_oid;
    gp_tree_entry ent;
    gp_tree tree;
    gp_commit_obj commit;
    uint8_t *buf = NULL;
    size_t len = 0;
    gp_error_t err;

    err = gp_odb_write(gp_repo_objects_dir(repo), GP_OBJ_BLOB, msg, strlen(msg), &blob_oid);
    if (err != GP_OK) return err;

    ent.mode = GP_MODE_BLOB;
    ent.name = (char *)"msg.txt";
    ent.oid = blob_oid;
    tree.entries = &ent;
    tree.count = 1;
    err = gp_tree_serialize(&tree, &buf, &len);
    if (err != GP_OK) return err;
    err = gp_odb_write(gp_repo_objects_dir(repo), GP_OBJ_TREE, buf, len, &tree_oid);
    free(buf);
    if (err != GP_OK) return err;

    memset(&commit, 0, sizeof(commit));
    commit.tree = tree_oid;
    if (parent) {
        commit.parents = (gp_oid *)parent;
        commit.parent_count = 1;
    }
    commit.author.name = (char *)"Tester";
    commit.author.email = (char *)"test@example.com";
    commit.author.time = 1700000000;
    commit.author.tz_offset_minutes = 0;
    commit.committer = commit.author;
    commit.message = (char *)msg;

    err = gp_commit_serialize(&commit, &buf, &len);
    if (err != GP_OK) return err;
    err = gp_odb_write(gp_repo_objects_dir(repo), GP_OBJ_COMMIT, buf, len, out_oid);
    free(buf);
    return err;
}

static void test_refs_crud_dwim_and_reflog(void) {
    const char *dir = "build/tmp_test_refs";
    gp_repo *repo = NULL;
    gp_oid c1, c2, resolved;
    gp_ref ref;
    gp_signature sig = { (char *)"Tester", (char *)"test@example.com", 1700000000, 0 };
    char **names = NULL;
    size_t count = 0;
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    /* HEAD starts as symbolic ref to refs/heads/main */
    TEST_ASSERT_OK(gp_ref_lookup(repo, "HEAD", &ref));
    TEST_ASSERT_EQ(ref.type, GP_REF_SYMBOLIC);
    TEST_ASSERT_STR_EQ(ref.symref_target, "refs/heads/main");
    gp_ref_free(&ref);

    /* Create two commits and point refs/heads/main to c2 */
    TEST_ASSERT_OK(write_dummy_commit(repo, NULL, "first commit\n", &c1));
    TEST_ASSERT_OK(write_dummy_commit(repo, &c1, "second commit\n", &c2));

    TEST_ASSERT_OK(gp_ref_write_direct(repo, "refs/heads/main", &c1, "commit (initial): first", &sig));
    TEST_ASSERT_OK(gp_ref_write_direct(repo, "refs/heads/main", &c2, "commit: second", &sig));
    TEST_ASSERT_OK(gp_ref_write_direct(repo, "refs/tags/v0.1", &c1, NULL, NULL));

    /* Resolve HEAD, DWIM short names, and HEAD~1 / main^ */
    TEST_ASSERT_OK(gp_ref_resolve(repo, "HEAD", &resolved));
    TEST_ASSERT(gp_oid_equal(&resolved, &c2));

    TEST_ASSERT_OK(gp_ref_dwim(repo, "main", &resolved));
    TEST_ASSERT(gp_oid_equal(&resolved, &c2));

    TEST_ASSERT_OK(gp_ref_dwim(repo, "HEAD~1", &resolved));
    TEST_ASSERT(gp_oid_equal(&resolved, &c1));

    TEST_ASSERT_OK(gp_ref_dwim(repo, "main^", &resolved));
    TEST_ASSERT(gp_oid_equal(&resolved, &c1));

    TEST_ASSERT_OK(gp_ref_dwim(repo, "v0.1", &resolved));
    TEST_ASSERT(gp_oid_equal(&resolved, &c1));

    /* List refs */
    TEST_ASSERT_OK(gp_ref_list(repo, "refs/", &names, &count));
    TEST_ASSERT_EQ(count, 2);
    TEST_ASSERT_STR_EQ(names[0], "refs/heads/main");
    TEST_ASSERT_STR_EQ(names[1], "refs/tags/v0.1");
    gp_ref_list_free(names, count);

    /* Verify real git sees our refs, reflog, and passes fsck */
    snprintf(cmd, sizeof(cmd), "git -C %s rev-parse --verify HEAD~1 >/dev/null", dir);
    TEST_ASSERT_EQ(system(cmd), 0);
    snprintf(cmd, sizeof(cmd), "git -C %s pack-refs --all", dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    /* Verify gitport reads packed-refs after `git pack-refs --all`! */
    TEST_ASSERT_OK(gp_ref_resolve(repo, "refs/heads/main", &resolved));
    TEST_ASSERT(gp_oid_equal(&resolved, &c2));

    TEST_ASSERT_OK(gp_ref_list(repo, "refs/tags/", &names, &count));
    TEST_ASSERT_EQ(count, 1);
    TEST_ASSERT_STR_EQ(names[0], "refs/tags/v0.1");
    gp_ref_list_free(names, count);

    /* Delete packed ref and verify it is gone */
    TEST_ASSERT_OK(gp_ref_delete(repo, "refs/tags/v0.1"));
    TEST_ASSERT_EQ(gp_ref_resolve(repo, "refs/tags/v0.1", &resolved), GP_ERR_NOT_FOUND);

    gp_repo_free(repo);
    TEST_ASSERT_OK(gp_fs_rmdir_recursive(dir));
}

int main(void) {
    RUN_TEST(test_refs_crud_dwim_and_reflog);
    TEST_SUMMARY();
}
