/**
 * @file numeric.h
 * @brief Small numeric helpers (MATHS layer): clamp, interpolation, sinc,
 *        maximum of an array and binary search.
 */
#ifndef NUMERIC_H
#define NUMERIC_H

/** @brief The constant pi (C99 does not guarantee M_PI). */
#define NUM_PI 3.14159265358979323846

/**
 * @brief Limits x to the interval [lo, hi].
 * @return lo if x < lo, hi if x > hi, otherwise x. A NaN input returns lo.
 */
double num_clamp(double x, double lo, double hi);

/**
 * @brief Linear interpolation between a and b.
 * @param a start value
 * @param b end value
 * @param t 0 gives a, 1 gives b, values in between give points on the segment
 */
double num_lerp(double a, double b, double t);

/**
 * @brief The sinc function: sin(x)/x, with sinc(0) = 1.
 *
 * It describes the diffraction pattern of a single slit.
 */
double num_sinc(double x);

/**
 * @brief Returns the largest value of an array.
 * @param values the array
 * @param n number of elements
 * @return the maximum, or 0 if values is NULL or n <= 0
 */
double num_max_value(const double *values, int n);

/**
 * @brief Binary search in a sorted (non-decreasing) array.
 *
 * Finds the first index i with sorted[i] >= value. Used to turn a random
 * number into a position on the screen (inverse cumulative distribution).
 *
 * @param sorted non-decreasing array
 * @param n number of elements
 * @param value searched value
 * @return the index, n-1 if value is larger than all elements,
 *         or -1 if sorted is NULL or n <= 0
 */
int num_lower_bound(const double *sorted, int n, double value);

#endif
