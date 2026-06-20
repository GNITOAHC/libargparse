// test_runner.h - a minimal assertion framework for libargparse tests.
//
// Usage:
//   TEST_BEGIN();
//   ASSERT(condition, "message");
//   ASSERT_EQ_INT(expected, actual);
//   ASSERT_STR(expected, actual);
//   return TEST_END();   // returns non-zero if any assertion failed

#pragma once

#include <stdio.h>
#include <string.h>

static int tr_failures = 0;
static int tr_checks = 0;

#define TEST_BEGIN()                                                           \
    do {                                                                       \
        tr_failures = 0;                                                       \
        tr_checks = 0;                                                         \
        printf("  [%s]\n", __FILE__);                                          \
    } while (0)

#define ASSERT(cond, msg)                                                      \
    do {                                                                       \
        tr_checks++;                                                           \
        if (!(cond)) {                                                         \
            tr_failures++;                                                     \
            printf("    FAIL %s:%d: %s\n", __FILE__, __LINE__, msg);           \
        }                                                                      \
    } while (0)

#define ASSERT_EQ_INT(expected, actual)                                        \
    do {                                                                       \
        long tr_e = (long)(expected);                                          \
        long tr_a = (long)(actual);                                            \
        tr_checks++;                                                           \
        if (tr_e != tr_a) {                                                    \
            tr_failures++;                                                     \
            printf("    FAIL %s:%d: expected %ld, got %ld\n", __FILE__,        \
                   __LINE__, tr_e, tr_a);                                      \
        }                                                                      \
    } while (0)

#define ASSERT_STR(expected, actual)                                           \
    do {                                                                       \
        const char *tr_e = (expected);                                         \
        const char *tr_a = (actual);                                           \
        tr_checks++;                                                           \
        if (tr_a == NULL || strcmp(tr_e, tr_a) != 0) {                         \
            tr_failures++;                                                     \
            printf("    FAIL %s:%d: expected \"%s\", got \"%s\"\n", __FILE__,  \
                   __LINE__, tr_e, (tr_a != NULL) ? tr_a : "(null)");          \
        }                                                                      \
    } while (0)

#define TEST_END()                                                             \
    (printf("    %d checks, %d failures\n", tr_checks, tr_failures),           \
     tr_failures)
