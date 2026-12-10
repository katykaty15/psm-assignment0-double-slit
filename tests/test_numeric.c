/**
 * @file test_numeric.c
 * @brief Unit tests for maths/numeric.
 */
#include <stddef.h>
#include "test_framework.h"
#include "numeric.h"

#define EPS 1e-12

static void test_clamp(void) {
    CHECK_NEAR(num_clamp(5, 0, 10), 5, EPS);
    CHECK_NEAR(num_clamp(-1, 0, 10), 0, EPS);
    CHECK_NEAR(num_clamp(11, 0, 10), 10, EPS);
    CHECK_NEAR(num_clamp(NAN, 0, 10), 0, EPS);
}

static void test_lerp(void) {
    CHECK_NEAR(num_lerp(2, 6, 0), 2, EPS);
    CHECK_NEAR(num_lerp(2, 6, 1), 6, EPS);
    CHECK_NEAR(num_lerp(2, 6, 0.25), 3, EPS);
}

static void test_sinc(void) {
    CHECK_NEAR(num_sinc(0), 1, EPS);
    CHECK_NEAR(num_sinc(NUM_PI), 0, 1e-9);
    CHECK_NEAR(num_sinc(NUM_PI / 2), 2 / NUM_PI, 1e-9);
    CHECK_NEAR(num_sinc(-NUM_PI / 2), 2 / NUM_PI, 1e-9); /* even function */
}

static void test_max_value(void) {
    double v[] = {1, 7, -3, 7, 2};
    CHECK_NEAR(num_max_value(v, 5), 7, EPS);
    CHECK_NEAR(num_max_value(v, 1), 1, EPS);
    CHECK_NEAR(num_max_value(NULL, 5), 0, EPS);
    CHECK_NEAR(num_max_value(v, 0), 0, EPS);
}

static void test_lower_bound(void) {
    double s[] = {0.1, 0.3, 0.3, 0.6, 1.0};
    CHECK(num_lower_bound(s, 5, 0.0) == 0);
    CHECK(num_lower_bound(s, 5, 0.1) == 0);
    CHECK(num_lower_bound(s, 5, 0.2) == 1);
    CHECK(num_lower_bound(s, 5, 0.3) == 1); /* first of the equal values */
    CHECK(num_lower_bound(s, 5, 0.9) == 4);
    CHECK(num_lower_bound(s, 5, 5.0) == 4); /* larger than all */
    CHECK(num_lower_bound(NULL, 5, 0.5) == -1);
    CHECK(num_lower_bound(s, 0, 0.5) == -1);
}

void run_numeric_tests(void) {
    test_clamp();
    test_lerp();
    test_sinc();
    test_max_value();
    test_lower_bound();
}
