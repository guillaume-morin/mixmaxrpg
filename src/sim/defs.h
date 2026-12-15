#ifndef MMR_SIM_DEFS_H
#define MMR_SIM_DEFS_H

/* ============================================================================
 * sim/defs.h -- immutable content definitions (data, not code).
 *
 * Every piece of content is a const struct in a table under sim/data/.
 * Adding a boon, an enemy or a skill means adding one table row; no new
 * function is needed unless the content introduces a new *rule*.
 *
 * Runtime state never copies these structs: it stores indices into the
 * tables (ClassId, skill index, enemy index, ...). That keeps save files
 * small and lets content be edited without migrating saves, as long as
 * table order is preserved (append, don't reorder).
 * ========================================================================== */

#include "sim/types.h"

/* --- Classes --------------------------------------------------------------- */

/** How a class picks its target and what its basic action does. */
typedef enum {
    ACTION_STRIKE_FRONT,  /**< hit the first alive foe (Warrior) */
    ACTION_HEAL_LOWEST,   /**< heal the most hurt ally, else smite (Priest) */
    ACTION_BLAST_ALL,     /**< hit every foe at reduced damage (Mage) */
    ACTION_STAB_WEAKEST,  /**< hit the lowest-HP foe (Rogue) */
} ActionKind;

typedef struct {
    const char *name;
    const char *blurb;
    Role        role;
    ActionKind  action;
    float       base_hp;
    float       base_damage;
    float       base_heal;        /**< 0 for non-healers */
    float       action_interval;  /**< seconds between actions at speed x1 */
    float       aoe_factor;       /**< damage factor for ACTION_BLAST_ALL */
    float       base_crit;
    float       base_tag_chance[TAG_COUNT];
    TagMask     applies;          /**< tags this class's action can apply */
    int         unlock_best_floor;/**< joins when guild best floor >= this */
} ClassDef;

/* --- Skills ---------------------------------------------------------------- */

#define SKILL_BRANCHES       3
#define SKILL_TIERS          2
#define SKILLS_PER_CLASS     (SKILL_BRANCHES * SKILL_TIERS)

typedef struct {
    const char *name;
    const char *desc;     /**< printf-free text; value shown by UI */
    Tag         tag;      /**< displayed keyword */
    Effect      effect;   /**< value is per rank */
} SkillDef;

typedef struct {
    const char *branch_names[SKILL_BRANCHES];
    /** index = branch * SKILL_TIERS + tier */
    SkillDef    skills[SKILLS_PER_CLASS];
} SkillTreeDef;

/* --- Enemies --------------------------------------------------------------- */

typedef enum {
    FOE_SPRITE_SLIME,
    FOE_SPRITE_BAT,
    FOE_SPRITE_GOBLIN,
    FOE_SPRITE_SKELETON,
    FOE_SPRITE_COUNT
} FoeSprite;

typedef struct {
    const char *name;
    FoeSprite   sprite;
    float       hp;
    float       attack;
    float       interval;
    float       gold;
    float       xp;
} EnemyDef;

/* --- Boons and relics ------------------------------------------------------ */

typedef enum {
    RARITY_COMMON,
    RARITY_RARE,
} Rarity;

typedef struct {
    const char *name;
    const char *desc;
    Tag         tag;
    Rarity      rarity;
    Effect      effect;
} BoonDef;

#define RELIC_MAX_EFFECTS 2

typedef struct {
    const char *name;
    const char *desc;
    Tag         tag;
    Effect      effects[RELIC_MAX_EFFECTS];
} RelicDef;

/* --- Accessors (implemented in sim/data/ files) ------------------------------- */

const ClassDef     *def_class(ClassId id);
const SkillTreeDef *def_skill_tree(ClassId id);
const char         *def_tag_name(Tag tag);

int             def_enemy_count(void);
const EnemyDef *def_enemy(int index);
int             def_boss_count(void);
const EnemyDef *def_boss(int index);

int             def_boon_count(void);
const BoonDef  *def_boon(int index);

int             def_relic_count(void);
const RelicDef *def_relic(int index);

#endif
