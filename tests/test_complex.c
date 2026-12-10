#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "complex.h"

/* Returns 1 if x and y are practically equal (doubles can have rounding errors). */
static int approx_equal(double x, double y) {
    return fabs(x - y) < 1e-9;
}

static void test_create(void) {
    Complex z = complex_create(1.5, -2.0);
    assert(approx_equal(z.re, 1.5) && approx_equal(z.im, -2.0));
}

static void test_add(void) {
    Complex r = complex_add(complex_create(1, 2), complex_create(3, 4));
    assert(approx_equal(r.re, 4) && approx_equal(r.im, 6));
}

static void test_sub(void) {
    Complex r = complex_sub(complex_create(5, 7), complex_create(2, 3));
    assert(approx_equal(r.re, 3) && approx_equal(r.im, 4));
}

static void test_mul(void) {
    /* (1+2i)(3+4i) = 3 + 4i + 6i + 8i^2 = 3 - 8 + 10i = -5 + 10i */
    Complex r = complex_mul(complex_create(1, 2), complex_create(3, 4));
    assert(approx_equal(r.re, -5) && approx_equal(r.im, 10));

    /* i * i = -1 */
    Complex i2 = complex_mul(complex_create(0, 1), complex_create(0, 1));
    assert(approx_equal(i2.re, -1) && approx_equal(i2.im, 0));
}

static void test_abs(void) {
    assert(approx_equal(complex_abs(complex_create(3, 4)), 5));
    assert(approx_equal(complex_abs(complex_create(0, 0)), 0));
    assert(approx_equal(complex_abs(complex_create(-3, -4)), 5));
}

int main(void) {
    test_create();
    test_add();
    test_sub();
    test_mul();
    test_abs();
    printf("All tests passed!\n");
    return 0;
}