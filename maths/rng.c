/**
 * @file rng.c
 * @brief Implementation of the xorshift64* generator.
 */
#include <stddef.h>
#include "rng.h"

/** Used instead of a zero seed. */
#define RNG_DEFAULT_SEED 0x9E3779B97F4A7C15ULL

void rng_seed(Rng *rng, uint64_t seed) {
    if (rng == NULL) {
        return;
    }
    rng->state = (seed == 0) ? RNG_DEFAULT_SEED : seed;
}

uint64_t rng_next_u64(Rng *rng) {
    uint64_t x;
    if (rng == NULL) {
        return 0;
    }
    x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

double rng_uniform(Rng *rng) {
    if (rng == NULL) {
        return 0.0;
    }
    /* keep the top 53 bits: exactly the precision of a double */
    return (double)(rng_next_u64(rng) >> 11) * (1.0 / 9007199254740992.0);
}
