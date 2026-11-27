#include "gitport/gitport.h"
#include "test_framework.h"

static void test_version_string(void) {
    TEST_ASSERT_STR_EQ(gp_version_string(), GITPORT_VERSION_STRING);
}

static void test_error_names(void) {
    TEST_ASSERT_STR_EQ(gp_error_name(GP_OK), "GP_OK");
    TEST_ASSERT_STR_EQ(gp_error_name(GP_ERR_IO), "GP_ERR_IO");
    TEST_ASSERT_STR_EQ(gp_error_name(GP_ERR_NOT_FOUND), "GP_ERR_NOT_FOUND");
    gp_clear_error();
    TEST_ASSERT_STR_EQ(gp_last_error(), "");
}

int main(void) {
    RUN_TEST(test_version_string);
    RUN_TEST(test_error_names);
    TEST_SUMMARY();
}
