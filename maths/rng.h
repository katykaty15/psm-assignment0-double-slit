/**
 * @file rng.h
 * @brief Pseudo-random number generator (xorshift64*), written from scratch.
 *
 * Quantum mechanics says that we can only predict the probability of where
 * a photon lands. The particle mode uses this generator to "roll the dice"
 * for every photon. A seed makes the results repeatable, which is needed
 * for testing.
 */
#ifndef RNG_H
#define RNG_H

#include <stdint.h>

/** @brief Generator state. */
typedef struct {
    uint64_t state; /**< internal state, never 0 */
} Rng;

/**
 * @brief Initialises the generator.
 * @param rng generator (ignored if NULL)
 * @param seed starting value; 0 is replaced by a fixed non-zero constant,
 *             because xorshift would stay 0 forever
 */
void rng_seed(Rng *rng, uint64_t seed);

/**
 * @brief Returns the next 64-bit pseudo-random number.
 * @param rng generator (returns 0 if NULL)
 */
uint64_t rng_next_u64(Rng *rng);

/**
 * @brief Returns a uniformly distributed number in [0, 1).
 * @param rng generator (returns 0 if NULL)
 */
double rng_uniform(Rng *rng);

#endif
