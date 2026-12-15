/* ============================================================================
 * sim/data/loot.c -- boons (temporary, one run) and relics (permanent).
 *
 * Boons: drafted between floors (pick 1 of BAL_BOON_CHOICES). Every pick is
 * its own multiplicative source, so picking "Fury" twice gives 1.2 x 1.2.
 * Rare boons are worth roughly twice a common one.
 *
 * Relics: dropped by bosses, kept across runs (until a future prestige).
 * APPEND ONLY: relic indices are stored in save files.
 * ========================================================================== */

#include "sim/defs.h"

#include <stddef.h>

#define STAT(s, v)   { EFFECT_STAT,       (s), (v) }
#define TPOW(t, v)   { EFFECT_TAG_POWER,  (t), (v) }
#define TCHC(t, v)   { EFFECT_TAG_CHANCE, (t), (v) }
#define VS(t, v)     { EFFECT_DMG_VS_TAG, (t), (v) }

static const BoonDef BOONS[] = {
    { "Fury",          "Party deals +20% damage.",          TAG_CRIT,     RARITY_COMMON, STAT(STAT_DAMAGE, 0.20f) },
    { "Swiftness",     "Party acts +12% faster.",           TAG_TAUNT,    RARITY_COMMON, STAT(STAT_ATTACK_SPEED, 0.12f) },
    { "Vigor",         "Party gains +25% max HP.",          TAG_SHIELD,   RARITY_COMMON, STAT(STAT_MAX_HP, 0.25f) },
    { "Kindling",      "Burn deals +40% damage.",           TAG_BURN,     RARITY_COMMON, TPOW(TAG_BURN, 0.40f) },
    { "Open Wounds",   "Bleed deals +40% damage.",          TAG_BLEED,    RARITY_COMMON, TPOW(TAG_BLEED, 0.40f) },
    { "Sanctuary",     "Healing +30%.",                     TAG_HEAL,     RARITY_COMMON, STAT(STAT_HEAL_POWER, 0.30f) },
    { "Bulwark",       "Shields +40% stronger.",            TAG_SHIELD,   RARITY_COMMON, TPOW(TAG_SHIELD, 0.40f) },
    { "Greed",         "+30% gold this run.",               TAG_MARK,     RARITY_COMMON, STAT(STAT_GOLD_FIND, 0.30f) },
    { "Wisdom",        "+30% XP this run.",                 TAG_BLESSING, RARITY_COMMON, STAT(STAT_XP_GAIN, 0.30f) },
    { "Sharp Eyes",    "+8% crit chance.",                  TAG_CRIT,     RARITY_COMMON, STAT(STAT_CRIT_CHANCE, 0.08f) },
    { "Wildfire",      "+25% chance to apply Burn.",        TAG_BURN,     RARITY_RARE,   TCHC(TAG_BURN, 0.25f) },
    { "Hemomancy",     "+20% chance to apply Bleed.",       TAG_BLEED,    RARITY_RARE,   TCHC(TAG_BLEED, 0.20f) },
    { "Hunter's Mark", "+20% chance to Mark the target.",   TAG_MARK,     RARITY_RARE,   TCHC(TAG_MARK, 0.20f) },
    { "Permafrost",    "+15% chance to Chill foes.",        TAG_CHILL,    RARITY_RARE,   TCHC(TAG_CHILL, 0.15f) },
    { "Pyre",          "+30% damage vs Burning foes.",      TAG_BURN,     RARITY_RARE,   VS(TAG_BURN, 0.30f) },
    { "Executioner",   "+30% damage vs Bleeding foes.",     TAG_BLEED,    RARITY_RARE,   VS(TAG_BLEED, 0.30f) },
};

static const RelicDef RELICS[] = {
    { "Ember Heart",    "Burn +50% damage, +10% Burn chance.", TAG_BURN,
      { TPOW(TAG_BURN, 0.50f), TCHC(TAG_BURN, 0.10f) } },
    { "Vampire Fang",   "Bleed +50% damage, +5% Bleed chance.", TAG_BLEED,
      { TPOW(TAG_BLEED, 0.50f), TCHC(TAG_BLEED, 0.05f) } },
    { "Frost Rune",     "+12% Chill chance, +20% vs Chilled.", TAG_CHILL,
      { TCHC(TAG_CHILL, 0.12f), VS(TAG_CHILL, 0.20f) } },
    { "Lucky Coin",     "+50% gold.", TAG_MARK,
      { STAT(STAT_GOLD_FIND, 0.50f), { EFFECT_NONE, 0, 0.0f } } },
    { "Saint's Bone",   "Healing +40%, Blessing +30%.", TAG_HEAL,
      { STAT(STAT_HEAL_POWER, 0.40f), TPOW(TAG_BLESSING, 0.30f) } },
    { "Assassin's Eye", "+5% crit chance, +50% crit damage.", TAG_CRIT,
      { STAT(STAT_CRIT_CHANCE, 0.05f), STAT(STAT_CRIT_DAMAGE, 0.50f) } },
    { "Troll Blood",    "+30% max HP.", TAG_SHIELD,
      { STAT(STAT_MAX_HP, 0.30f), { EFFECT_NONE, 0, 0.0f } } },
    { "Seer's Lens",    "+10% Mark chance, +20% vs Marked.", TAG_MARK,
      { TCHC(TAG_MARK, 0.10f), VS(TAG_MARK, 0.20f) } },
};

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

int def_boon_count(void)  { return COUNT(BOONS); }
int def_relic_count(void) { return COUNT(RELICS); }

const BoonDef *def_boon(int index) {
    if (index < 0 || index >= COUNT(BOONS)) return NULL;
    return &BOONS[index];
}

const RelicDef *def_relic(int index) {
    if (index < 0 || index >= COUNT(RELICS)) return NULL;
    return &RELICS[index];
}
