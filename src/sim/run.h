#ifndef MMR_SIM_RUN_H
#define MMR_SIM_RUN_H

/* ============================================================================
 * sim/run.h -- state of one dungeon run (openspec/specs/runs).
 *
 * A run is a sequence of floors; a floor is BAL_WAVES_PER_FLOOR waves, the
 * last one a boss. After each boss the party drafts a boon. The run ends on
 * wipe or retreat. Gold, XP and relics are credited to the Guild the moment
 * they are earned, so ending a run never loses them; only boons are lost.
 *
 * Run state is NOT saved: quitting mid-run just ends the run.
 * ========================================================================== */

#include "sim/balance.h"
#include "sim/stats.h"
#include "sim/types.h"

typedef enum {
    RUN_IDLE,       /**< no run: player is at the guild */
    RUN_FIGHTING,
    RUN_WAVE_CLEAR, /**< short pause between waves */
    RUN_BOON_PICK,  /**< floor cleared, waiting for sim_pick_boon */
    RUN_OVER,       /**< ended, waiting for sim_leave_run */
} RunPhase;

typedef enum {
    RUN_END_NONE,
    RUN_END_WIPE,
    RUN_END_RETREAT,
} RunEnd;

typedef struct {
    bool        present;     /**< member is in this run */
    bool        alive;
    Num         hp;
    Num         shield;
    float       timer;       /**< counts up to stats.interval */
    float       bless_timer;
    float       bless_bonus;
    int         shield_giver; /**< ally who gave the current shield (damage meter) */
    MemberStats stats;
} Ally;

typedef struct {
    bool  alive;
    bool  boss;
    int   def;          /**< index into def_enemy / def_boss */
    Num   hp;
    Num   max_hp;
    Num   attack;
    Num   gold;
    Num   xp;
    float interval;
    float timer;
    int   burn_stacks;
    Num   burn_dmg;     /**< per stack per tick */
    int   bleed_stacks;
    Num   bleed_dmg;    /**< per stack per tick */
    float dot_timer;
    int   burn_src;     /**< ally who applied the burn / bleed (damage meter) */
    int   bleed_src;
    float chill_timer;
    float mark_timer;
    float mark_bonus;
} Foe;

#define RUN_MAX_BOONS 64

typedef struct {
    RunPhase   phase;
    RunEnd     end;
    int        floor;        /**< 1-based */
    int        wave;         /**< 1..BAL_WAVES_PER_FLOOR */
    int        depth;        /**< waves started this run, from 0: drives scaling */
    float      phase_timer;
    float      wave_time;    /**< seconds spent in the current wave (enrage) */
    float      elapsed;

    Ally       allies[CLASS_COUNT];
    Foe        foes[BAL_MAX_FOES];

    int        boons[RUN_MAX_BOONS];
    int        boon_count;
    int        offer[BAL_BOON_CHOICES];
    PartyStats party;

    /* Run summary, shown on the results screen. */
    Num        gold_earned;
    Num        xp_earned;
    int        kills;
    int        start_floor;
    int        relics_found;
    int        levels_gained;
} Run;

/** true if the wave being fought is a boss wave. */
bool run_is_boss_wave(const Run *run);
int  run_alive_allies(const Run *run);
int  run_alive_foes(const Run *run);
/** Foe attack multiplier from enrage (1.0 until BAL_ENRAGE_AFTER). */
float combat_enrage_mult(const Run *run);

#endif
