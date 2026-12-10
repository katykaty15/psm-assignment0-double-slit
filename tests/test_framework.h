/**
 * @file test_framework.h
 * @brief A tiny unit-test framework written from scratch.
 *
 * CHECK(cond) records a failure (with file and line) instead of stopping,
 * so one run reports every broken test.
 */
#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <math.h>
#include <stdio.h>

/** Number of checks executed (defined in test_main.c). */
extern int g_checks_run;
/** Number of checks that failed (defined in test_main.c). */
extern int g_checks_failed;

/** @brief Checks that a condition is true. */
#define CHECK(cond)                                                        \
    do {                                                                   \
        g_checks_run++;                                                    \
        if (!(cond)) {                                                     \
            g_checks_failed++;                                             \
            printf("  FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond);     \
        }                                                                  \
    } while (0)

/** @brief Checks that two doubles differ by less than eps. */
#define CHECK_NEAR(a, b, eps) CHECK(fabs((double)(a) - (double)(b)) < (eps))

/* One function per test file, called from test_main.c. */
void run_complex_tests(void);
void run_vec3_tests(void);
void run_numeric_tests(void);
void run_rng_tests(void);
void run_simulation_tests(void);
void run_view_map_tests(void);

#endif
