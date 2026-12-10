/**
 * @file test_rng.c
 * @brief Unit tests for maths/rng.
 */
#include <stddef.h>
#include "test_framework.h"
#include "rng.h"

static void test_same_seed_same_sequence(void) {
    Rng a, b;
    int i, same = 1;
    rng_seed(&a, 42);
    rng_seed(&b, 42);
    for (i = 0; i < 100; i++) {
        if (rng_next_u64(&a) != rng_next_u64(&b)) {
            same = 0;
        }
    }
    CHECK(same);
}

static void test_zero_seed(void) {
    Rng r;
    rng_seed(&r, 0);
    CHECK(r.state != 0);
    CHECK(rng_next_u64(&r) != 0);
}

static void test_uniform_range_and_mean(void) {
    Rng r;
    int i, in_range = 1;
    double sum = 0;
    rng_seed(&r, 7);
    for (i = 0; i < 100000; i++) {
        double u = rng_uniform(&r);
        if (u < 0.0 || u >= 1.0) {
            in_range = 0;
        }
        sum += u;
    }
    CHECK(in_range);
    CHECK_NEAR(sum / 100000.0, 0.5, 0.01); /* mean of U[0,1) is 1/2 */
}

static void test_null(void) {
    rng_seed(NULL, 5); /* must not crash */
    CHECK(rng_next_u64(NULL) == 0);
    CHECK(rng_uniform(NULL) == 0.0);
}

void run_rng_tests(void) {
    test_same_seed_same_sequence();
    test_zero_seed();
    test_uniform_range_and_mean();
    test_null();
}
