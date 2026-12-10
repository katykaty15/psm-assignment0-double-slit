/**
 * @file complex.c
 * @brief Implementation of the complex number module.
 */
#include <math.h>
#include "complex.h"

Complex complex_create(double re, double im) {
    Complex z;
    z.re = re;
    z.im = im;
    return z;
}

Complex complex_add(Complex a, Complex b) {
    return complex_create(a.re + b.re, a.im + b.im);
}

Complex complex_sub(Complex a, Complex b) {
    return complex_create(a.re - b.re, a.im - b.im);
}

Complex complex_mul(Complex a, Complex b) {
    double re = a.re * b.re - a.im * b.im;
    double im = a.re * b.im + a.im * b.re;
    return complex_create(re, im);
}

Complex complex_scale(Complex a, double k) {
    return complex_create(a.re * k, a.im * k);
}

double complex_abs(Complex a) {
    return sqrt(complex_abs2(a));
}

double complex_abs2(Complex a) {
    return a.re * a.re + a.im * a.im;
}

Complex complex_expi(double phase) {
    return complex_create(cos(phase), sin(phase));
}
