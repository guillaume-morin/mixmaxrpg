#ifndef MMR_SIM_GUILD_H
#define MMR_SIM_GUILD_H

/* ============================================================================
 * sim/guild.h -- persistent progression (what survives between runs).
 *
 * Everything in Guild is saved. Nothing here knows about combat: the run
 * credits gold and XP through guild_add_gold / guild_add_xp.
 * ========================================================================== */

#include "sim/defs.h"
#include "sim/types.h"

#include <stdint.h>

#define GUILD_MAX_RELICS 32 /* stored as a bit mask */

typedef struct {
    bool unlocked;
    int  level;
    Num  xp;                          /**< progress toward next level */
    int  skill_points;                /**< unspent */
    int  skill_rank[SKILLS_PER_CLASS];
    int  gear_level[GEAR_SLOT_COUNT];
} Member;

typedef struct {
    Num      gold;
    Num      lifetime_gold;
    int      best_floor;   /**< deepest floor reached (starts at 1) */
    int      runs_started;
    uint32_t relics;       /**< bit i set = relic i owned */
    double   play_seconds; /**< real time played on this save (shown on the slot) */
    int64_t  saved_at;     /**< Unix time of the last save, 0 = never (set by save.c) */
    Member   members[CLASS_COUNT];
} Guild;

void guild_init(Guild *g);

/* --- Curves ---------------------------------------------------------------- */
Num guild_xp_to_next(int level);
Num guild_gear_cost(GearSlot slot, int level);

/* --- Queries --------------------------------------------------------------- */
int  guild_member_count(const Guild *g);
bool guild_has_relic(const Guild *g, int relic);
int  guild_relic_count(const Guild *g);

/**
 * Can `skill` of `cls` be ranked up now? On false, *why (if non-NULL) gets a
 * short human-readable reason for the UI.
 */
bool guild_can_rank_skill(const Guild *g, ClassId cls, int skill, const char **why);
bool guild_can_buy_gear(const Guild *g, ClassId cls, GearSlot slot);

/* --- Commands (return false and change nothing when not allowed) ----------- */
bool guild_rank_skill(Guild *g, ClassId cls, int skill);
bool guild_buy_gear(Guild *g, ClassId cls, GearSlot slot);
/** Refund every skill point of a member (free respec in the prototype). */
void guild_reset_skills(Guild *g, ClassId cls);

void guild_add_gold(Guild *g, Num amount);
/** Adds XP, returns the number of levels gained. */
int  guild_add_xp(Guild *g, ClassId cls, Num amount);
void guild_add_relic(Guild *g, int relic);

/**
 * Unlock every class whose unlock floor is now reached. Sets out_new[c] to
 * true for classes unlocked by THIS call. Returns how many were unlocked.
 */
int guild_update_unlocks(Guild *g, bool out_new[CLASS_COUNT]);

#endif
