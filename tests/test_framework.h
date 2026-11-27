#ifndef GITPORT_TEST_FRAMEWORK_H
#define GITPORT_TEST_FRAMEWORK_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_tests_run = 0;
static int g_tests_failed = 0;
static int g_current_test_failed = 0;

#define TEST_FAIL_MSG(fmt, ...)                                                \
    do {                                                                       \
        fprintf(stderr, "  FAIL %s:%d: " fmt "\n", __FILE__, __LINE__,         \
                __VA_ARGS__);                                                  \
        g_current_test_failed = 1;                                             \
        return;                                                                \
    } while (0)

#define TEST_ASSERT(cond)                                                      \
    do {                                                                       \
        if (!(cond)) {                                                         \
            TEST_FAIL_MSG("assertion failed: %s", #cond);                      \
        }                                                                      \
    } while (0)

#define TEST_ASSERT_EQ(actual, expected)                                       \
    do {                                                                       \
        long long _a = (long long)(actual);                                    \
        long long _e = (long long)(expected);                                  \
        if (_a != _e) {                                                        \
            TEST_FAIL_MSG("expected %s == %lld, got %lld", #actual, _e, _a);   \
        }                                                                      \
    } while (0)

#define TEST_ASSERT_OK(expr)                                                   \
    do {                                                                       \
        gp_error_t _rc = (expr);                                               \
        if (_rc != GP_OK) {                                                    \
            TEST_FAIL_MSG("%s failed with %s (%d): %s", #expr,                 \
                          gp_error_name(_rc), (int)_rc, gp_last_error());      \
        }                                                                      \
    } while (0)

#define TEST_ASSERT_STR_EQ(actual, expected)                                   \
    do {                                                                       \
        const char *_a = (actual);                                             \
        const char *_e = (expected);                                           \
        if (!_a || !_e || strcmp(_a, _e) != 0) {                               \
            TEST_FAIL_MSG("expected \"%s\", got \"%s\"",                       \
                          _e ? _e : "(null)", _a ? _a : "(null)");             \
        }                                                                      \
    } while (0)

#define TEST_ASSERT_MEM_EQ(actual, expected, len)                              \
    do {                                                                       \
        if (memcmp((actual), (expected), (len)) != 0) {                        \
            TEST_FAIL_MSG("memory mismatch (%zu bytes) for %s",                \
                          (size_t)(len), #actual);                             \
        }                                                                      \
    } while (0)

#define RUN_TEST(fn)                                                           \
    do {                                                                       \
        g_tests_run++;                                                         \
        g_current_test_failed = 0;                                             \
        fn();                                                                  \
        if (g_current_test_failed) {                                           \
            g_tests_failed++;                                                  \
            fprintf(stderr, "[FAIL] %s\n", #fn);                               \
        } else {                                                               \
            printf("[PASS] %s\n", #fn);                                        \
        }                                                                      \
    } while (0)

#define TEST_SUMMARY()                                                         \
    do {                                                                       \
        printf("\nSummary: %d/%d tests passed.\n",                             \
               g_tests_run - g_tests_failed, g_tests_run);                     \
        return g_tests_failed ? 1 : 0;                                         \
    } while (0)

#endif /* GITPORT_TEST_FRAMEWORK_H */
