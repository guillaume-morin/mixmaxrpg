#ifndef MMR_SIM_BALANCE_H
#define MMR_SIM_BALANCE_H

/* ============================================================================
 * sim/balance.h -- every tuning knob of the economy in one place.
 *
 * Content (names, per-class numbers, skill trees, enemies, boons, relics)
 * lives in sim/data/. Curves and global rules live here. When balancing,
 * edit this file and run `minmaxrpg_balance` (tools/balance.c) to see
 * how far automated runs get.
 * ========================================================================== */

/* --- Run structure --------------------------------------------------------- */
#define BAL_WAVES_PER_FLOOR       4     /* last wave of each floor is the boss */
#define BAL_MAX_FOES              4     /* enemies on screen at once */
#define BAL_WAVE_CLEAR_DELAY      0.9f  /* seconds between waves */
#define BAL_BOON_CHOICES          3
#define BAL_FLOOR_HEAL_FRAC       0.35f /* heal between floors, fraction of max HP */
#define BAL_REVIVE_HP_FRAC        0.30f /* fallen members return at floor end */

/* --- Enemy scaling (depth = waves cleared since the run began, from 0) ------ */
#define BAL_ENEMY_HP_GROWTH       1.14
#define BAL_ENEMY_ATK_GROWTH      1.10
#define BAL_ENEMY_REWARD_GROWTH   1.13
#define BAL_BOSS_HP_MULT          7.0
#define BAL_BOSS_ATK_MULT         1.8
#define BAL_BOSS_REWARD_MULT      6.0

/* --- Member progression ---------------------------------------------------- */
#define BAL_XP_BASE               10.0
#define BAL_XP_GROWTH             1.32
#define BAL_LEVEL_STAT_BONUS      0.10  /* +10% HP and damage per level, linear */
#define BAL_SKILL_POINTS_PER_LVL  1
#define BAL_SKILL_MAX_RANK        5
#define BAL_SKILL_TIER2_REQ       3     /* ranks in tier 1 needed to open tier 2 */

/* --- Gear (light gear: upgraded, never swapped) ---------------------------- */
#define BAL_GEAR_STAT_GROWTH      1.12  /* x1.12 per level: weapon dmg, armor HP */
#define BAL_GEAR_COST_GROWTH      1.38
#define BAL_GEAR_WEAPON_BASE_COST 15.0
#define BAL_GEAR_ARMOR_BASE_COST  12.0

/* --- Combat rules ---------------------------------------------------------- */
#define BAL_DOT_INTERVAL          1.0f  /* seconds between Burn/Bleed ticks */
#define BAL_BURN_MAX_STACKS       5
#define BAL_BURN_DMG_FRAC         0.25f /* per stack, fraction of applier damage */
#define BAL_BLEED_MAX_STACKS      10
#define BAL_BLEED_DMG_FRAC        0.15f /* per stack; loses 1 stack per tick */
#define BAL_CHILL_DURATION        3.0f
#define BAL_CHILL_SLOW            0.40f /* chilled foes act 40% slower */
#define BAL_MARK_DURATION         4.0f
#define BAL_MARK_BONUS            0.25f /* +25% damage taken, x Mark power */
#define BAL_SHIELD_FRAC           0.15f /* shield = 15% max HP x Shield power */
#define BAL_BLESS_DURATION        4.0f
#define BAL_BLESS_BONUS           0.30f /* +30% damage, x Blessing power */
#define BAL_BASE_CRIT_MULT        2.0f
/* Enrage: prevents endless stalemates (healer out-sustaining foes). After
 * BAL_ENRAGE_AFTER seconds in a wave, foe attack grows by BAL_ENRAGE_RATE
 * per second (linear, +15%/s). Keeps runs short and decisive. */
#define BAL_ENRAGE_AFTER          20.0f
#define BAL_ENRAGE_RATE           0.15f

/* --- Loot ------------------------------------------------------------------ */
#define BAL_RELIC_DROP_CHANCE     0.25f /* per boss kill, if relics remain */

#endif
