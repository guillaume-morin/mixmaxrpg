#ifndef MMR_SIM_INTERNAL_H
#define MMR_SIM_INTERNAL_H

/* ============================================================================
 * sim/internal.h -- functions shared between sim/ .c files only.
 *
 * Not part of the public API: code outside src/sim/ must not include this.
 * ========================================================================== */

#include "sim/sim.h"

/* sim.c */
void sim_emit(Sim *sim, EventKind kind, Side actor_side, int actor, Side target_side,
              int target, Num amount, int tag, int value, bool crit);
/** Recompute one ally's stats; keeps the HP ratio when the ally is alive. */
void sim_refresh_ally(Sim *sim, ClassId cls);
/** Recompute every present ally + party stats (after a boon or relic). */
void sim_refresh_all(Sim *sim);

/* combat.c */
void combat_spawn_wave(Sim *sim);
void combat_update(Sim *sim, float dt);

#endif
