#define GITPORT_IMPLEMENTATION
#include "gitport.h"
#include "test_framework.h"

static void test_single_header_smoke(void) {
    TEST_ASSERT_STR_EQ(gp_version_string(), GITPORT_VERSION_STRING);
    gp_clear_error();
    TEST_ASSERT_STR_EQ(gp_last_error(), "");
    TEST_ASSERT_STR_EQ(gp_error_name(GP_OK), "GP_OK");
}

int main(void) {
    RUN_TEST(test_single_header_smoke);
    TEST_SUMMARY();
}
