/*
 * test.h - a tiny assertion helper for host-side unit tests.
 *
 * Each test file includes the C file under test directly, so tests can see
 * its static variables. CHECK records a failure and keeps going; main()
 * returns non-zero if anything failed.
 */
#ifndef TEST_H
#define TEST_H

#include <stdio.h>

static int t_checks;
static int t_failed;

#define CHECK(cond) do {                                              \
        t_checks++;                                                   \
        if (!(cond)) {                                                \
            t_failed++;                                               \
            printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
        }                                                             \
    } while (0)

#define CHECK_EQ(a, b) do {                                           \
        long long t_a = (long long)(a), t_b = (long long)(b);         \
        t_checks++;                                                   \
        if (t_a != t_b) {                                             \
            t_failed++;                                               \
            printf("  FAIL %s:%d: %s == %s (%lld vs %lld)\n",         \
                   __FILE__, __LINE__, #a, #b, t_a, t_b);             \
        }                                                             \
    } while (0)

#define RUN(fn) do { printf("%s\n", #fn); fn(); } while (0)

#define TEST_REPORT() do {                                            \
        printf("%d checks, %d failed\n", t_checks, t_failed);         \
        return t_failed ? 1 : 0;                                      \
    } while (0)

#endif
