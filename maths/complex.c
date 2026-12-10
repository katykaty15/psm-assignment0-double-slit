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

double complex_abs(Complex a) {
    return sqrt(a.re * a.re + a.im * a.im);
}