/* sim/rng.c -- see rng.h. */

#include "sim/rng.h"

void rng_seed(Rng *rng, uint64_t seed) {
    rng->state = seed ? seed : 0x9E3779B97F4A7C15ull;
}

uint64_t rng_next(Rng *rng) {
    uint64_t x = rng->state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    rng->state = x;
    return x * 0x2545F4914F6CDD1Dull;
}

float rng_float(Rng *rng) {
    return (float)(rng_next(rng) >> 40) / (float)(1ull << 24);
}

int rng_int(Rng *rng, int n) {
    if (n <= 0) return 0;
    return (int)(rng_next(rng) % (uint64_t)n);
}

int rng_chance(Rng *rng, float p) {
    if (p <= 0.0f) return 0;
    if (p >= 1.0f) return 1;
    return rng_float(rng) < p;
}
