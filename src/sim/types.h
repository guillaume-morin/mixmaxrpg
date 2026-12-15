#ifndef MMR_SIM_TYPES_H
#define MMR_SIM_TYPES_H

/* ============================================================================
 * sim/types.h -- vocabulary shared by every simulation module.
 *
 * The simulation layer (everything under src/sim/) is pure C11 with NO SDL
 * dependency. It can be compiled, run and unit-tested headless. The
 * presentation layer reads sim state and calls sim commands; the sim never
 * calls back into presentation. Communication sim -> view goes through the
 * event queue (see sim/events.h).
 * ========================================================================== */

#include <stdbool.h>
#include <stdint.h>

/**
 * Game-economy number. A double covers values up to ~1.8e308, which is
 * enough for a prototype. Every economy value goes through this typedef so it
 * can be swapped for a big-number type later without touching call sites
 * that only pass numbers around.
 */
typedef double Num;

/* --- Classes ---------------------------------------------------------------- */

/** Party member classes. Max one member per class (openspec/specs/party). */
typedef enum {
    CLASS_WARRIOR,
    CLASS_PRIEST,
    CLASS_MAGE,
    CLASS_ROGUE,
    CLASS_COUNT
} ClassId;

typedef enum {
    ROLE_TANK,
    ROLE_HEALER,
    ROLE_DAMAGE,
} Role;

/* --- Tags (openspec/specs/combat, "Statuses") ------------------------------ */

/**
 * Keywords carried by skills, boons and relics. Synergies come from tags
 * multiplying across sources. Order matters only for save compatibility of
 * nothing (tags are never saved), so new tags can be inserted freely.
 */
typedef enum {
    TAG_TAUNT,
    TAG_SHIELD,
    TAG_BURN,
    TAG_CHILL,
    TAG_BLEED,
    TAG_CRIT,
    TAG_HEAL,
    TAG_BLESSING,
    TAG_MARK,
    TAG_COUNT
} Tag;

/** Bit mask of tags. */
typedef unsigned TagMask;
#define TAG_BIT(t) (1u << (unsigned)(t))

/* --- Gear ----------------------------------------------------------------- */

typedef enum {
    GEAR_WEAPON,
    GEAR_ARMOR,
    GEAR_SLOT_COUNT
} GearSlot;

/* --- Stats and effects ----------------------------------------------------- */

/** Scalar stats a member has. Effects target these or a tag. */
typedef enum {
    STAT_DAMAGE,       /**< multiplier on damage dealt */
    STAT_MAX_HP,       /**< multiplier on max HP */
    STAT_ATTACK_SPEED, /**< multiplier on actions per second */
    STAT_HEAL_POWER,   /**< multiplier on healing done */
    STAT_CRIT_CHANCE,  /**< additive, 0..1 */
    STAT_CRIT_DAMAGE,  /**< additive to the crit multiplier */
    STAT_GOLD_FIND,    /**< multiplier on gold earned (party-wide) */
    STAT_XP_GAIN,      /**< multiplier on XP earned (party-wide) */
    STAT_COUNT
} StatId;

/**
 * What an Effect changes.
 *
 *   EFFECT_STAT        -> stat `target` (StatId) gets `value` (mult or add,
 *                         see stats.c for which stats are additive)
 *   EFFECT_TAG_POWER   -> strength of tag `target` (Tag) +value (x100%)
 *   EFFECT_TAG_CHANCE  -> chance to apply tag `target` on action, +value
 *   EFFECT_DMG_VS_TAG  -> +value damage against enemies affected by tag
 *                         `target` (Burn, Bleed, Chill, Mark)
 */
typedef enum {
    EFFECT_NONE,
    EFFECT_STAT,
    EFFECT_TAG_POWER,
    EFFECT_TAG_CHANCE,
    EFFECT_DMG_VS_TAG,
} EffectKind;

typedef struct {
    EffectKind kind;
    int        target; /**< StatId or Tag depending on kind */
    float      value;  /**< per rank for skills, flat for boons/relics */
} Effect;

#endif
