/**
 * @file numeric.c
 * @brief Implementation of the numeric helpers.
 */
#include <math.h>
#include <stddef.h>
#include "numeric.h"

double num_clamp(double x, double lo, double hi) {
    if (!(x >= lo)) { /* also catches NaN */
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

double num_lerp(double a, double b, double t) {
    return a + (b - a) * t;
}

double num_sinc(double x) {
    if (fabs(x) < 1e-12) {
        return 1.0;
    }
    return sin(x) / x;
}

double num_max_value(const double *values, int n) {
    int i;
    double best;
    if (values == NULL || n <= 0) {
        return 0.0;
    }
    best = values[0];
    for (i = 1; i < n; i++) {
        if (values[i] > best) {
            best = values[i];
        }
    }
    return best;
}

int num_lower_bound(const double *sorted, int n, double value) {
    int lo = 0;
    int hi;
    if (sorted == NULL || n <= 0) {
        return -1;
    }
    hi = n - 1;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (sorted[mid] >= value) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    return lo;
}
