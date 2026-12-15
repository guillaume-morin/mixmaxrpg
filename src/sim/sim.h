#ifndef MMR_SIM_SIM_H
#define MMR_SIM_SIM_H

/* ============================================================================
 * sim/sim.h -- public facade of the simulation.
 *
 * The presentation layer only ever:
 *   - reads `sim.guild` and `sim.run` (const access),
 *   - calls the sim_* commands below,
 *   - drains `sim.events`.
 *
 * Commands validate their preconditions and return false (changing nothing)
 * when the action is not allowed, so UI code can call them blindly from a
 * button handler.
 * ========================================================================== */

#include "sim/events.h"
#include "sim/guild.h"
#include "sim/rng.h"
#include "sim/run.h"

typedef struct Sim {
    Guild      guild;
    Run        run;
    Rng        rng;
    EventQueue events;
} Sim;

void sim_init(Sim *sim, uint64_t seed);

/** Advance the simulation by dt seconds (call at a fixed rate). */
void sim_tick(Sim *sim, float dt);

/* --- Commands -------------------------------------------------------------- */
bool sim_start_run(Sim *sim);
bool sim_pick_boon(Sim *sim, int choice);   /**< 0..BAL_BOON_CHOICES-1 */
bool sim_retreat(Sim *sim);
bool sim_leave_run(Sim *sim);               /**< RUN_OVER -> RUN_IDLE */
bool sim_rank_skill(Sim *sim, ClassId cls, int skill);
bool sim_buy_gear(Sim *sim, ClassId cls, GearSlot slot);
void sim_reset_skills(Sim *sim, ClassId cls);

/* --- Debug (dev builds / balancing) ----------------------------------------- */
void sim_debug_grant(Sim *sim, Num gold, int skill_points);

/** Count real (not sped-up) play time on the current save. */
void sim_add_play_time(Sim *sim, double seconds);
/** Replace the guild (after loading a save slot) and reset any run. */
void sim_load_guild(Sim *sim, const Guild *guild);

#endif
