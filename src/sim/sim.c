/* ============================================================================
 * sim/sim.c -- run phases, floor transitions, boon draft and player commands.
 *
 * Phase machine:
 *
 *   IDLE --start_run--> FIGHTING --all foes dead--> WAVE_CLEAR --delay-->
 *        +-- not boss wave: next wave, FIGHTING
 *        +-- boss wave:     floor clear (heal, revive, unlocks) -> BOON_PICK
 *   BOON_PICK --pick_boon--> FIGHTING (wave 1 of next floor)
 *   any active phase --wipe / retreat--> OVER --leave_run--> IDLE
 * ========================================================================== */

#include "sim/internal.h"

#include "sim/balance.h"
#include "sim/defs.h"

#include <string.h>

/* --- Internal helpers (see internal.h) ------------------------------------- */

void sim_emit(Sim *sim, EventKind kind, Side actor_side, int actor, Side target_side,
              int target, Num amount, int tag, int value, bool crit) {
    const SimEvent ev = {
        .kind = kind, .actor_side = actor_side, .actor = actor,
        .target_side = target_side, .target = target,
        .amount = amount, .tag = tag, .value = value, .crit = crit,
    };
    events_push(&sim->events, &ev);
}

void sim_refresh_ally(Sim *sim, ClassId cls) {
    Ally *a = &sim->run.allies[cls];
    if (!a->present) return;
    const Num old_max = a->stats.max_hp;
    stats_compute_member(&sim->guild, cls, sim->run.boons, sim->run.boon_count, &a->stats);
    if (a->alive && old_max > 0) {
        a->hp = a->hp * (a->stats.max_hp / old_max);
    }
}

void sim_refresh_all(Sim *sim) {
    for (int c = 0; c < CLASS_COUNT; c++) sim_refresh_ally(sim, (ClassId)c);
    stats_compute_party(&sim->guild, sim->run.boons, sim->run.boon_count, &sim->run.party);
}

/* --- Run queries (run.h) --------------------------------------------------- */

bool run_is_boss_wave(const Run *run) {
    return run->wave == BAL_WAVES_PER_FLOOR;
}

int run_alive_allies(const Run *run) {
    int n = 0;
    for (int c = 0; c < CLASS_COUNT; c++) n += (run->allies[c].present && run->allies[c].alive);
    return n;
}

int run_alive_foes(const Run *run) {
    int n = 0;
    for (int i = 0; i < BAL_MAX_FOES; i++) n += run->foes[i].alive;
    return n;
}

/* --- Phase transitions ----------------------------------------------------- */

static void join_run(Sim *sim, ClassId cls) {
    Ally *a = &sim->run.allies[cls];
    memset(a, 0, sizeof(*a));
    a->present = true;
    a->alive   = true;
    stats_compute_member(&sim->guild, cls, sim->run.boons, sim->run.boon_count, &a->stats);
    a->hp = a->stats.max_hp;
}

static void end_run(Sim *sim, RunEnd why) {
    sim->run.phase = RUN_OVER;
    sim->run.end   = why;
    sim_emit(sim, EV_RUN_OVER, SIDE_ALLY, 0, SIDE_ALLY, 0, 0, -1, (int)why, false);
}

/** Pick BAL_BOON_CHOICES distinct boons. Rares are offered 1/3 as often. */
static void roll_boon_offer(Sim *sim) {
    const int total = def_boon_count();
    int picked = 0;
    int guard  = 0;
    while (picked < BAL_BOON_CHOICES && guard++ < 1000) {
        const int b = rng_int(&sim->rng, total);
        if (def_boon(b)->rarity == RARITY_RARE && !rng_chance(&sim->rng, 0.34f)) continue;
        bool dup = false;
        for (int k = 0; k < picked; k++) dup |= (sim->run.offer[k] == b);
        if (!dup) sim->run.offer[picked++] = b;
    }
    /* Fallback if the table is too small: allow duplicates. */
    while (picked < BAL_BOON_CHOICES) sim->run.offer[picked++] = rng_int(&sim->rng, total);
}

static void clear_floor(Sim *sim) {
    Run   *run   = &sim->run;
    Guild *guild = &sim->guild;

    sim_emit(sim, EV_FLOOR_CLEAR, SIDE_ALLY, 0, SIDE_ALLY, 0, 0, -1, run->floor, false);
    run->floor++;
    if (run->floor > guild->best_floor) guild->best_floor = run->floor;

    /* New members join on the spot: a reward moment mid-run. */
    bool fresh[CLASS_COUNT];
    if (guild_update_unlocks(guild, fresh) > 0) {
        for (int c = 0; c < CLASS_COUNT; c++) {
            if (!fresh[c]) continue;
            join_run(sim, (ClassId)c);
            sim_emit(sim, EV_UNLOCK, SIDE_ALLY, c, SIDE_ALLY, c, 0, -1, 0, false);
        }
    }

    /* Rest between floors: revive the fallen, heal everyone a bit. */
    for (int c = 0; c < CLASS_COUNT; c++) {
        Ally *a = &run->allies[c];
        if (!a->present) continue;
        if (!a->alive) {
            a->alive = true;
            a->hp    = a->stats.max_hp * BAL_REVIVE_HP_FRAC;
        } else {
            a->hp += a->stats.max_hp * BAL_FLOOR_HEAL_FRAC;
            if (a->hp > a->stats.max_hp) a->hp = a->stats.max_hp;
        }
        a->timer = 0;
    }

    roll_boon_offer(sim);
    run->phase = RUN_BOON_PICK;
}

static void next_wave(Sim *sim) {
    sim->run.wave++;
    sim->run.depth++;
    combat_spawn_wave(sim);
    sim->run.phase = RUN_FIGHTING;
}

/* --- Public API ------------------------------------------------------------ */

void sim_init(Sim *sim, uint64_t seed) {
    memset(sim, 0, sizeof(*sim));
    guild_init(&sim->guild);
    rng_seed(&sim->rng, seed);
    events_clear(&sim->events);
    sim->run.phase = RUN_IDLE;
}

void sim_tick(Sim *sim, float dt) {
    Run *run = &sim->run;
    switch (run->phase) {
    case RUN_FIGHTING:
        run->elapsed += dt;
        combat_update(sim, dt);
        if (run_alive_allies(run) == 0) {
            end_run(sim, RUN_END_WIPE);
        } else if (run_alive_foes(run) == 0) {
            run->phase       = RUN_WAVE_CLEAR;
            run->phase_timer = BAL_WAVE_CLEAR_DELAY;
        }
        break;
    case RUN_WAVE_CLEAR:
        run->elapsed += dt;
        run->phase_timer -= dt;
        if (run->phase_timer <= 0) {
            if (run_is_boss_wave(run)) clear_floor(sim);
            else next_wave(sim);
        }
        break;
    case RUN_IDLE:
    case RUN_BOON_PICK:
    case RUN_OVER:
    default:
        break; /* waiting for a player command */
    }
}

bool sim_start_run(Sim *sim) {
    if (sim->run.phase != RUN_IDLE) return false;

    memset(&sim->run, 0, sizeof(sim->run));
    Run *run = &sim->run;
    run->floor       = 1;
    run->start_floor = 1;
    run->wave        = 1;
    run->depth       = 0;
    sim->guild.runs_started++;

    for (int c = 0; c < CLASS_COUNT; c++) {
        if (sim->guild.members[c].unlocked) join_run(sim, (ClassId)c);
    }
    stats_compute_party(&sim->guild, run->boons, run->boon_count, &run->party);

    combat_spawn_wave(sim);
    run->phase = RUN_FIGHTING;
    return true;
}

bool sim_pick_boon(Sim *sim, int choice) {
    Run *run = &sim->run;
    if (run->phase != RUN_BOON_PICK || choice < 0 || choice >= BAL_BOON_CHOICES) return false;

    if (run->boon_count < RUN_MAX_BOONS) run->boons[run->boon_count++] = run->offer[choice];
    sim_refresh_all(sim);

    run->wave = 0; /* next_wave increments to 1 */
    next_wave(sim);
    return true;
}

bool sim_retreat(Sim *sim) {
    const RunPhase p = sim->run.phase;
    if (p != RUN_FIGHTING && p != RUN_WAVE_CLEAR && p != RUN_BOON_PICK) return false;
    end_run(sim, RUN_END_RETREAT);
    return true;
}

bool sim_leave_run(Sim *sim) {
    if (sim->run.phase != RUN_OVER) return false;
    sim->run.phase = RUN_IDLE;
    return true;
}

bool sim_rank_skill(Sim *sim, ClassId cls, int skill) {
    if (sim->run.phase != RUN_IDLE) return false;
    return guild_rank_skill(&sim->guild, cls, skill);
}

bool sim_buy_gear(Sim *sim, ClassId cls, GearSlot slot) {
    if (sim->run.phase != RUN_IDLE) return false;
    return guild_buy_gear(&sim->guild, cls, slot);
}

void sim_reset_skills(Sim *sim, ClassId cls) {
    if (sim->run.phase != RUN_IDLE) return;
    guild_reset_skills(&sim->guild, cls);
}

void sim_debug_grant(Sim *sim, Num gold, int skill_points) {
    guild_add_gold(&sim->guild, gold);
    for (int c = 0; c < CLASS_COUNT; c++) {
        if (sim->guild.members[c].unlocked) sim->guild.members[c].skill_points += skill_points;
    }
}

void sim_add_play_time(Sim *sim, double seconds) {
    if (seconds > 0) sim->guild.play_seconds += seconds;
}

void sim_load_guild(Sim *sim, const Guild *guild) {
    sim->guild = *guild;
    memset(&sim->run, 0, sizeof(sim->run));
    sim->run.phase = RUN_IDLE;
    events_clear(&sim->events);
}
