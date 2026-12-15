#ifndef MMR_SIM_RNG_H
#define MMR_SIM_RNG_H

/* ============================================================================
 * sim/rng.h -- small deterministic PRNG (xorshift64*).
 *
 * The sim owns its own RNG instead of calling SDL_rand/rand so that a run is
 * fully reproducible from a seed. Tests and the balance tool rely on this.
 * ========================================================================== */

#include <stdint.h>

typedef struct {
    uint64_t state;
} Rng;

void     rng_seed(Rng *rng, uint64_t seed);
uint64_t rng_next(Rng *rng);
/** Uniform float in [0, 1). */
float    rng_float(Rng *rng);
/** Uniform int in [0, n). n must be > 0. */
int      rng_int(Rng *rng, int n);
/** true with probability p (clamped to [0, 1]). */
int      rng_chance(Rng *rng, float p);

#endif
