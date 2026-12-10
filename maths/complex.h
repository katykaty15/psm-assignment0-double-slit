/**
 * @file complex.h
 * @brief Complex number arithmetic, written from scratch (MATHS layer).
 *
 * A complex number z = re + im*i is used in the simulation to represent
 * a light wave at one point: its modulus is the amplitude and its argument
 * is the phase. Adding waves = adding complex numbers.
 */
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

/** @brief Returns a * b, using (a+bi)(c+di) = (ac-bd) + (ad+bc)i. */
Complex complex_mul(Complex a, Complex b);

/**
 * @brief Multiplies a complex number by a real number.
 * @param a complex number
 * @param k real factor
 * @return k*a
 */
Complex complex_scale(Complex a, double k);

/** @brief Returns the modulus |a| = sqrt(re^2 + im^2). */
double complex_abs(Complex a);

/**
 * @brief Returns the squared modulus |a|^2 = re^2 + im^2.
 *
 * In optics the intensity of light is the squared modulus of the amplitude.
 */
double complex_abs2(Complex a);

/**
 * @brief Euler's formula: returns e^(i*phase) = cos(phase) + i*sin(phase).
 * @param phase angle in radians
 * @return a unit complex number with the given argument
 */
Complex complex_expi(double phase);

#endif
