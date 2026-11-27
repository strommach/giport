#define GITPORT_IMPLEMENTATION
#include "gitport.h"
#include "test_framework.h"

static void test_single_header_smoke(void) {
    TEST_ASSERT_STR_EQ(gp_version_string(), GITPORT_VERSION_STRING);
    gp_clear_error();
    TEST_ASSERT_STR_EQ(gp_last_error(), "");
    TEST_ASSERT_STR_EQ(gp_error_name(GP_OK), "GP_OK");
}

static void test_single_header_workflow(void) {
    const char *dir = "build/tmp_test_single_header_repo";
    gp_repo *repo = NULL;
    gp_status_list st;
    gp_oid c1, head;
    gp_signature sig;
    FILE *fp;

    gp_fs_rmdir_recursive(dir);
    TEST_ASSERT_OK(gp_repo_init(&repo, dir, false));

    fp = fopen("build/tmp_test_single_header_repo/hello.txt", "wb");
    TEST_ASSERT(fp != NULL);
    fputs("hello from single header!\n", fp);
    fclose(fp);

    TEST_ASSERT_OK(gp_add(repo, "hello.txt"));

    sig.name = (char *)"Single Header";
    sig.email = (char *)"sh@gitport.dev";
    sig.time = 1700000000;
    sig.tz_offset_minutes = 0;

    TEST_ASSERT_OK(gp_commit(repo, "feat: single-header commit", &sig, &sig, &c1));
    TEST_ASSERT_OK(gp_ref_resolve(repo, "HEAD", &head));
    TEST_ASSERT(gp_oid_equal(&c1, &head));

    TEST_ASSERT_OK(gp_status(repo, false, &st));
    TEST_ASSERT_EQ(st.count, 0);
    gp_status_list_free(&st);

    gp_repo_free(repo);
    gp_fs_rmdir_recursive(dir);
}

int main(void) {
    RUN_TEST(test_single_header_smoke);
    RUN_TEST(test_single_header_workflow);
    TEST_SUMMARY();
}
