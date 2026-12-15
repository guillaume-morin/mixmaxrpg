/* ============================================================================
 * sim/data/enemies.c -- regular foes and bosses.
 *
 * Numbers are values at depth 0; sim/run.c scales them with depth using the
 * BAL_ENEMY_* curves. Floors cycle through bosses in table order.
 * ========================================================================== */

#include "sim/defs.h"

#include <stddef.h>

static const EnemyDef ENEMIES[] = {
    { "Slime",    FOE_SPRITE_SLIME,    20.0f, 3.0f, 1.6f, 2.0f, 2.0f },
    { "Bat",      FOE_SPRITE_BAT,      12.0f, 2.0f, 0.9f, 2.0f, 2.0f },
    { "Goblin",   FOE_SPRITE_GOBLIN,   26.0f, 4.0f, 1.3f, 3.0f, 3.0f },
    { "Skeleton", FOE_SPRITE_SKELETON, 34.0f, 5.0f, 1.8f, 4.0f, 3.0f },
};

static const EnemyDef BOSSES[] = {
    { "Slime King",   FOE_SPRITE_SLIME,    20.0f, 3.0f, 1.6f, 2.0f, 2.0f },
    { "Bat Matriarch",FOE_SPRITE_BAT,      14.0f, 2.5f, 0.9f, 2.0f, 2.0f },
    { "Goblin Chief", FOE_SPRITE_GOBLIN,   26.0f, 4.0f, 1.3f, 3.0f, 3.0f },
    { "Bone Lord",    FOE_SPRITE_SKELETON, 34.0f, 5.0f, 1.8f, 4.0f, 3.0f },
};

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

int def_enemy_count(void) { return COUNT(ENEMIES); }
int def_boss_count(void)  { return COUNT(BOSSES); }

const EnemyDef *def_enemy(int index) {
    if (index < 0 || index >= COUNT(ENEMIES)) return NULL;
    return &ENEMIES[index];
}

const EnemyDef *def_boss(int index) {
    if (index < 0 || index >= COUNT(BOSSES)) return NULL;
    return &BOSSES[index];
}
