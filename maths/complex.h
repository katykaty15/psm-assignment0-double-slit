#ifndef COMPLEX_H
#define COMPLEX_H

/** @brief A complex number re + im*i. */
typedef struct {
    double re; /**< real part */
    double im; /**< imaginary part */
} Complex;

/**
 * @brief Creates a complex number.
 * @param re real part
 * @param im imaginary part
 * @return the complex number re + im*i
 */
Complex complex_create(double re, double im);

/** @brief Returns a + b. */
Complex complex_add(Complex a, Complex b);

/** @brief Returns a - b. */
Complex complex_sub(Complex a, Complex b);

/** @brief Returns a * b. */
Complex complex_mul(Complex a, Complex b);

/** @brief Returns the modulus |a| = sqrt(re^2 + im^2). */
double complex_abs(Complex a);

#endif