#ifndef MMR_SIM_STATS_H
#define MMR_SIM_STATS_H

/* ============================================================================
 * sim/stats.h -- turns progression + run picks into effective numbers.
 *
 * Stacking rule (the heart of "exponential through synergies"):
 *
 *   - A SOURCE is one of: the member's skill tree, each gear slot, each
 *     owned relic, each boon picked this run.
 *   - Inside a source, values on the same stat ADD (5 ranks of +10% = +50%).
 *   - Across sources, multiplier stats MULTIPLY:
 *         damage = base x level x (1+tree) x (1+relic1) x (1+boon1) x ...
 *   - Chances (crit, tag chances) and crit damage always ADD.
 *
 * So two +20% boons give x1.44, not x1.40, and a tree build that matches
 * the relics you own compounds. Pure functions, no side effects.
 * ========================================================================== */

#include "sim/guild.h"
#include "sim/types.h"

typedef struct {
    Num   max_hp;
    Num   damage;       /**< per action, before target modifiers */
    Num   heal;         /**< per heal action (healers) */
    float interval;     /**< seconds between actions */
    float crit_chance;  /**< 0..1 */
    float crit_mult;    /**< damage multiplier on crit */
    float tag_power[TAG_COUNT];  /**< 1.0 = base strength */
    float tag_chance[TAG_COUNT]; /**< may exceed 1: extra stacks */
    float vs_tag[TAG_COUNT];     /**< damage multiplier vs foes with status */
} MemberStats;

typedef struct {
    float gold_mult;
    float xp_mult;
} PartyStats;

/**
 * Compute one member's effective stats.
 * @param boons       indices of boons picked this run (may be NULL if count 0)
 */
void stats_compute_member(const Guild *g, ClassId cls, const int *boons, int boon_count,
                          MemberStats *out);

void stats_compute_party(const Guild *g, const int *boons, int boon_count, PartyStats *out);

/** true if the stat combines additively across sources (chances, crit dmg). */
bool stats_is_additive(StatId stat);

#endif
