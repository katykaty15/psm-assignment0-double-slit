/**
 * @file test_complex.c
 * @brief Unit tests for maths/complex.
 */
#include "test_framework.h"
#include "complex.h"
#include "numeric.h"

#define EPS 1e-9

static void test_create(void) {
    Complex z = complex_create(1.5, -2.0);
    CHECK_NEAR(z.re, 1.5, EPS);
    CHECK_NEAR(z.im, -2.0, EPS);
}

static void test_add_sub(void) {
    Complex r = complex_add(complex_create(1, 2), complex_create(3, 4));
    CHECK_NEAR(r.re, 4, EPS);
    CHECK_NEAR(r.im, 6, EPS);
    r = complex_sub(complex_create(5, 7), complex_create(2, 3));
    CHECK_NEAR(r.re, 3, EPS);
    CHECK_NEAR(r.im, 4, EPS);
}

static void test_mul(void) {
    /* (1+2i)(3+4i) = 3 + 4i + 6i + 8i^2 = -5 + 10i */
    Complex r = complex_mul(complex_create(1, 2), complex_create(3, 4));
    CHECK_NEAR(r.re, -5, EPS);
    CHECK_NEAR(r.im, 10, EPS);
    /* i * i = -1 : the definition of i */
    r = complex_mul(complex_create(0, 1), complex_create(0, 1));
    CHECK_NEAR(r.re, -1, EPS);
    CHECK_NEAR(r.im, 0, EPS);
}

static void test_scale(void) {
    Complex r = complex_scale(complex_create(1, -3), 2.5);
    CHECK_NEAR(r.re, 2.5, EPS);
    CHECK_NEAR(r.im, -7.5, EPS);
}

static void test_abs(void) {
    CHECK_NEAR(complex_abs(complex_create(3, 4)), 5, EPS);
    CHECK_NEAR(complex_abs(complex_create(-3, -4)), 5, EPS);
    CHECK_NEAR(complex_abs(complex_create(0, 0)), 0, EPS);
    CHECK_NEAR(complex_abs2(complex_create(3, 4)), 25, EPS);
}

static void test_expi(void) {
    /* Euler: e^(i*pi) = -1, and |e^(i*x)| = 1 for every x */
    Complex r = complex_expi(NUM_PI);
    CHECK_NEAR(r.re, -1, EPS);
    CHECK_NEAR(r.im, 0, EPS);
    r = complex_expi(NUM_PI / 2);
    CHECK_NEAR(r.re, 0, EPS);
    CHECK_NEAR(r.im, 1, EPS);
    CHECK_NEAR(complex_abs(complex_expi(1.234)), 1, EPS);
    /* e^(ia) * e^(ib) = e^(i(a+b)) */
    r = complex_mul(complex_expi(0.3), complex_expi(0.5));
    CHECK_NEAR(r.re, complex_expi(0.8).re, EPS);
    CHECK_NEAR(r.im, complex_expi(0.8).im, EPS);
}

void run_complex_tests(void) {
    test_create();
    test_add_sub();
    test_mul();
    test_scale();
    test_abs();
    test_expi();
}
