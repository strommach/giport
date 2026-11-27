#include "internal/platform.h"
#include "test_framework.h"

static gp_error_t count_entries_cb(const char *name, bool is_dir, void *payload) {
    int *count = (int *)payload;
    GP_UNUSED(name);
    GP_UNUSED(is_dir);
    (*count)++;
    return GP_OK;
}

static void test_fs_read_write_and_dir(void) {
    const char *base = "build/tmp_test_platform";
    gp_buf file_path = GP_BUF_INIT;
    gp_buf content = GP_BUF_INIT;
    gp_stat_info st;
    int entry_count = 0;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(base));
    TEST_ASSERT(!gp_fs_exists(base));

    TEST_ASSERT_OK(gp_path_join(&file_path, base, "sub/dir/hello.txt"));
    TEST_ASSERT_OK(gp_fs_write_file(file_path.data, "hello gitport\n", 14, 0644));
    TEST_ASSERT(gp_fs_exists(file_path.data));
    TEST_ASSERT(gp_fs_is_file(file_path.data));
    TEST_ASSERT(gp_fs_is_dir(base));

    TEST_ASSERT_OK(gp_fs_stat(file_path.data, &st));
    TEST_ASSERT_EQ(st.size, 14);
    TEST_ASSERT(st.is_file);
    TEST_ASSERT(!st.is_dir);

    TEST_ASSERT_OK(gp_fs_read_file(file_path.data, &content));
    TEST_ASSERT_STR_EQ(content.data, "hello gitport\n");

    TEST_ASSERT_OK(gp_fs_listdir(base, count_entries_cb, &entry_count));
    TEST_ASSERT_EQ(entry_count, 1);

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(base));
    TEST_ASSERT(!gp_fs_exists(base));

    gp_buf_free(&file_path);
    gp_buf_free(&content);
}

static void test_lockfile_commit_and_rollback(void) {
    const char *base = "build/tmp_test_lock";
    const char *target = "build/tmp_test_lock/ref.txt";
    gp_lockfile lock = GP_LOCKFILE_INIT;
    gp_lockfile lock2 = GP_LOCKFILE_INIT;
    gp_buf content = GP_BUF_INIT;

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(base));

    /* Acquire, verify contention fails with GP_ERR_LOCKED, write & commit */
    TEST_ASSERT_OK(gp_lockfile_acquire(&lock, target));
    TEST_ASSERT_EQ(gp_lockfile_acquire(&lock2, target), GP_ERR_LOCKED);
    TEST_ASSERT_OK(gp_lockfile_write(&lock, "v1\n", 3));
    TEST_ASSERT_OK(gp_lockfile_commit(&lock));

    TEST_ASSERT_OK(gp_fs_read_file(target, &content));
    TEST_ASSERT_STR_EQ(content.data, "v1\n");

    /* Acquire, write, then rollback -> original file untouched */
    TEST_ASSERT_OK(gp_lockfile_acquire(&lock, target));
    TEST_ASSERT_OK(gp_lockfile_write(&lock, "corrupted\n", 10));
    gp_lockfile_rollback(&lock);

    TEST_ASSERT_OK(gp_fs_read_file(target, &content));
    TEST_ASSERT_STR_EQ(content.data, "v1\n");

    TEST_ASSERT_OK(gp_fs_rmdir_recursive(base));
    gp_buf_free(&content);
}

int main(void) {
    RUN_TEST(test_fs_read_write_and_dir);
    RUN_TEST(test_lockfile_commit_and_rollback);
    TEST_SUMMARY();
}
