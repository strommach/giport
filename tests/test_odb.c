#include "gitport/gitport.h"
#include "internal/platform.h"
#include "test_framework.h"

static void test_odb_hash_and_loose_roundtrip(void) {
    const char *base = "build/tmp_test_odb";
    const char *objects_dir = "build/tmp_test_odb/objects";
    const char *payload = "hello world\n";
    gp_oid hash_oid, write_oid;
    char hex[GP_OID_HEX_SIZE];
    gp_raw_object obj;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(base));

    /* Hash without writing */
    TEST_ASSERT_OK(gp_odb_hash(GP_OBJ_BLOB, payload, strlen(payload), &hash_oid));
    gp_oid_to_hex(&hash_oid, hex);
    TEST_ASSERT_STR_EQ(hex, "3b18e512dba79e4c8300dd08aeb37f8e728b8dad");
    TEST_ASSERT(!gp_odb_exists(objects_dir, &hash_oid));

    /* Write loose object */
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_BLOB, payload, strlen(payload), &write_oid));
    TEST_ASSERT(gp_oid_equal(&hash_oid, &write_oid));
    TEST_ASSERT(gp_odb_exists(objects_dir, &write_oid));

    /* Second write is idempotent */
    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_BLOB, payload, strlen(payload), &write_oid));

    /* Read back and verify */
    TEST_ASSERT_OK(gp_odb_read(objects_dir, &write_oid, &obj));
    TEST_ASSERT_EQ(obj.type, GP_OBJ_BLOB);
    TEST_ASSERT_EQ(obj.size, strlen(payload));
    TEST_ASSERT_MEM_EQ(obj.data, payload, strlen(payload));
    gp_raw_object_free(&obj);

    /* Missing object returns GP_ERR_NOT_FOUND */
    {
        gp_oid missing;
        TEST_ASSERT_OK(gp_oid_from_hex(&missing, "0000000000000000000000000000000000000001"));
        TEST_ASSERT_EQ(gp_odb_read(objects_dir, &missing, &obj), GP_ERR_NOT_FOUND);
    }

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(base));
}

static void test_odb_git_cli_interop(void) {
    const char *repo_dir = "build/tmp_test_odb_git";
    const char *objects_dir = "build/tmp_test_odb_git/.git/objects";
    const char *payload = "gitport interoperates with real git!\n";
    gp_oid oid;
    char hex[GP_OID_HEX_SIZE];
    char cmd[512];

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(repo_dir));
    TEST_ASSERT_OK(gp_fs_mkdir_p(repo_dir));

    /* Initialize a real git repo and write a blob using gitport */
    snprintf(cmd, sizeof(cmd), "git init -q %s", repo_dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    TEST_ASSERT_OK(gp_odb_write(objects_dir, GP_OBJ_BLOB, payload, strlen(payload), &oid));
    gp_oid_to_hex(&oid, hex);

    /* Verify real git can inspect and fsck the object written by gitport */
    snprintf(cmd, sizeof(cmd), "git -C %s cat-file -e %s", repo_dir, hex);
    TEST_ASSERT_EQ(system(cmd), 0);

    snprintf(cmd, sizeof(cmd), "git -C %s fsck --full --no-dangling >/dev/null 2>&1", repo_dir);
    TEST_ASSERT_EQ(system(cmd), 0);

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(repo_dir));
}

int main(void) {
    RUN_TEST(test_odb_hash_and_loose_roundtrip);
    RUN_TEST(test_odb_git_cli_interop);
    TEST_SUMMARY();
}
