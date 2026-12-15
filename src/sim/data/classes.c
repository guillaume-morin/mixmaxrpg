/* ============================================================================
 * sim/data/classes.c -- the four classes and their skill trees.
 *
 * Matches openspec/specs/party (class kits, unlock order) and
 * openspec/specs/progression (skill trees).
 * Skill effect values are PER RANK (max rank BAL_SKILL_MAX_RANK).
 * Within one skill tree, effects on the same stat add up; across sources
 * (tree, gear, each relic, each boon) they multiply. See sim/stats.c.
 * ========================================================================== */

#include "sim/defs.h"

#include <stddef.h>

#define STAT(s, v)   { EFFECT_STAT,       (s), (v) }
#define TPOW(t, v)   { EFFECT_TAG_POWER,  (t), (v) }
#define TCHC(t, v)   { EFFECT_TAG_CHANCE, (t), (v) }
#define VS(t, v)     { EFFECT_DMG_VS_TAG, (t), (v) }

static const ClassDef CLASSES[CLASS_COUNT] = {
    [CLASS_WARRIOR] = {
        .name = "Warrior", .blurb = "Taunts every foe. Hits the front enemy.",
        .role = ROLE_TANK, .action = ACTION_STRIKE_FRONT,
        .base_hp = 120.0f, .base_damage = 6.0f, .action_interval = 1.20f,
        .base_crit = 0.05f,
        .base_tag_chance = { [TAG_TAUNT] = 1.0f },
        .applies = TAG_BIT(TAG_BLEED) | TAG_BIT(TAG_SHIELD),
        .unlock_best_floor = 1,
    },
    [CLASS_PRIEST] = {
        .name = "Priest", .blurb = "Heals the most wounded ally, smites otherwise.",
        .role = ROLE_HEALER, .action = ACTION_HEAL_LOWEST,
        .base_hp = 70.0f, .base_damage = 3.0f, .base_heal = 9.0f, .action_interval = 1.50f,
        .base_crit = 0.05f,
        .applies = TAG_BIT(TAG_SHIELD) | TAG_BIT(TAG_BLESSING),
        .unlock_best_floor = 2,
    },
    [CLASS_MAGE] = {
        .name = "Mage", .blurb = "Blasts all foes and sets them on fire.",
        .role = ROLE_DAMAGE, .action = ACTION_BLAST_ALL,
        .base_hp = 60.0f, .base_damage = 5.0f, .action_interval = 1.80f,
        .aoe_factor = 0.6f, .base_crit = 0.05f,
        .base_tag_chance = { [TAG_BURN] = 0.50f },
        .applies = TAG_BIT(TAG_BURN) | TAG_BIT(TAG_CHILL),
        .unlock_best_floor = 4,
    },
    [CLASS_ROGUE] = {
        .name = "Rogue", .blurb = "Stabs the weakest foe. Crits often.",
        .role = ROLE_DAMAGE, .action = ACTION_STAB_WEAKEST,
        .base_hp = 75.0f, .base_damage = 8.0f, .action_interval = 0.90f,
        .base_crit = 0.15f,
        .base_tag_chance = { [TAG_BLEED] = 0.15f },
        .applies = TAG_BIT(TAG_BLEED) | TAG_BIT(TAG_MARK),
        .unlock_best_floor = 7,
    },
};

static const SkillTreeDef TREES[CLASS_COUNT] = {
    [CLASS_WARRIOR] = {
        .branch_names = { "Bulwark", "Berserker", "Warlord" },
        .skills = {
            { "Iron Skin",   "+12% max HP per rank.",                TAG_SHIELD, STAT(STAT_MAX_HP, 0.12f) },
            { "Shieldwall",  "+10% chance per rank to raise a Shield on attack.", TAG_SHIELD, TCHC(TAG_SHIELD, 0.10f) },
            { "Brutal",      "+10% damage per rank.",                TAG_BLEED,  STAT(STAT_DAMAGE, 0.10f) },
            { "Rend",        "+10% chance per rank to apply Bleed.", TAG_BLEED,  TCHC(TAG_BLEED, 0.10f) },
            { "Momentum",    "+6% attack speed per rank.",           TAG_TAUNT,  STAT(STAT_ATTACK_SPEED, 0.06f) },
            { "Bloodlust",   "+15% damage per rank vs Bleeding foes.", TAG_BLEED, VS(TAG_BLEED, 0.15f) },
        },
    },
    [CLASS_PRIEST] = {
        .branch_names = { "Light", "Discipline", "Zeal" },
        .skills = {
            { "Mend",      "+15% healing per rank.",                     TAG_HEAL,     STAT(STAT_HEAL_POWER, 0.15f) },
            { "Vitality",  "+12% max HP per rank.",                      TAG_HEAL,     STAT(STAT_MAX_HP, 0.12f) },
            { "Ward",      "+10% chance per rank to Shield the healed ally.", TAG_SHIELD, TCHC(TAG_SHIELD, 0.10f) },
            { "Aegis",     "+20% Shield strength per rank.",             TAG_SHIELD,   TPOW(TAG_SHIELD, 0.20f) },
            { "Blessing",  "+10% chance per rank to Bless the healed ally.", TAG_BLESSING, TCHC(TAG_BLESSING, 0.10f) },
            { "Fervor",    "+20% Blessing strength per rank.",           TAG_BLESSING, TPOW(TAG_BLESSING, 0.20f) },
        },
    },
    [CLASS_MAGE] = {
        .branch_names = { "Fire", "Frost", "Arcane" },
        .skills = {
            { "Kindle",    "+20% Burn damage per rank.",               TAG_BURN,  TPOW(TAG_BURN, 0.20f) },
            { "Inferno",   "+10% chance per rank to apply Burn.",      TAG_BURN,  TCHC(TAG_BURN, 0.10f) },
            { "Frostbite", "+8% chance per rank to Chill foes.",       TAG_CHILL, TCHC(TAG_CHILL, 0.08f) },
            { "Shatter",   "+15% damage per rank vs Chilled foes.",    TAG_CHILL, VS(TAG_CHILL, 0.15f) },
            { "Focus",     "+10% damage per rank.",                    TAG_BURN,  STAT(STAT_DAMAGE, 0.10f) },
            { "Haste",     "+6% cast speed per rank.",                 TAG_CHILL, STAT(STAT_ATTACK_SPEED, 0.06f) },
        },
    },
    [CLASS_ROGUE] = {
        .branch_names = { "Assassin", "Poisoner", "Trickster" },
        .skills = {
            { "Precision", "+3% crit chance per rank.",              TAG_CRIT,  STAT(STAT_CRIT_CHANCE, 0.03f) },
            { "Lethality", "+25% crit damage per rank.",             TAG_CRIT,  STAT(STAT_CRIT_DAMAGE, 0.25f) },
            { "Serrated",  "+10% chance per rank to apply Bleed.",   TAG_BLEED, TCHC(TAG_BLEED, 0.10f) },
            { "Hemorrhage","+20% Bleed damage per rank.",            TAG_BLEED, TPOW(TAG_BLEED, 0.20f) },
            { "Expose",    "+10% chance per rank to Mark the target.", TAG_MARK, TCHC(TAG_MARK, 0.10f) },
            { "Exploit",   "+15% damage per rank vs Marked foes.",   TAG_MARK,  VS(TAG_MARK, 0.15f) },
        },
    },
};

static const char *const TAG_NAMES[TAG_COUNT] = {
    [TAG_TAUNT] = "Taunt", [TAG_SHIELD] = "Shield", [TAG_BURN] = "Burn",
    [TAG_CHILL] = "Chill", [TAG_BLEED] = "Bleed",   [TAG_CRIT] = "Crit",
    [TAG_HEAL] = "Heal",   [TAG_BLESSING] = "Blessing", [TAG_MARK] = "Mark",
};

const ClassDef *def_class(ClassId id) {
    if ((int)id < 0 || id >= CLASS_COUNT) return NULL;
    return &CLASSES[id];
}

const SkillTreeDef *def_skill_tree(ClassId id) {
    if ((int)id < 0 || id >= CLASS_COUNT) return NULL;
    return &TREES[id];
}

const char *def_tag_name(Tag tag) {
    if ((int)tag < 0 || tag >= TAG_COUNT) return "?";
    return TAG_NAMES[tag];
}
