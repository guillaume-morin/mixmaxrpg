#ifndef MMR_GFX_ART_H
#define MMR_GFX_ART_H

/* ============================================================================
 * gfx/art.h -- every sprite the game draws.
 *
 * Two sources:
 *   - Characters, foes and icons: string art in gfx/art_data.c (one char =
 *     one pixel, palette letters). Edited as text, turned into textures at
 *     startup. Same approach as adlez's procedural assets, but as data.
 *   - Dungeon backdrop: assets/sprites/tileset.png, the adlez tileset
 *     (16x16 tiles, 8 columns). If the PNG is missing the scene falls back
 *     to flat colours, so the game always runs.
 *
 * Sprites face RIGHT in the data. Foes are drawn flipped to face the party.
 * ========================================================================== */

#include "gfx/palette.h"
#include "platform/sprite.h"
#include "sim/defs.h"

#include <stdbool.h>

typedef enum {
    SPR_WARRIOR,
    SPR_PRIEST,
    SPR_MAGE,
    SPR_ROGUE,
    SPR_SLIME,
    SPR_BAT,
    SPR_GOBLIN,
    SPR_SKELETON,
    SPR_CROWN,
    /* Tag icons, same order as Tag. */
    ICON_TAUNT,
    ICON_SHIELD,
    ICON_BURN,
    ICON_CHILL,
    ICON_BLEED,
    ICON_CRIT,
    ICON_HEAL,
    ICON_BLESSING,
    ICON_MARK,
    ICON_GOLD,
    ICON_POINT,
    ICON_LOCK,
    SPR_COUNT
} SpriteId;

/* Tiles of the adlez tileset (column, row in 16 px cells). */
typedef enum {
    TILE_DUNGEON_WALL,
    TILE_DUNGEON_BANNER,
    TILE_DUNGEON_STATUE,
    TILE_FLOOR,
    TILE_FLOOR_ALT,
    TILE_COUNT
} TileId;

#define TILE_SIZE 16

typedef struct {
    Sprite sprites[SPR_COUNT];
    Sprite tileset;
    bool   has_tileset;
} Art;

/** `asset_dir` is the folder holding sprites/tileset.png (e.g. "assets"). */
bool art_init(Art *art, SDL_Renderer *renderer, const char *asset_dir);
void art_shutdown(Art *art);

int  art_width(const Art *art, SpriteId id);
int  art_height(const Art *art, SpriteId id);

void art_draw(const Art *art, SDL_Renderer *r, SpriteId id, int x, int y, bool flip_h);
/** Integer scale (bosses), colour modulation (hit flash, dimming). */
void art_draw_ex(const Art *art, SDL_Renderer *r, SpriteId id, int x, int y, int scale,
                 bool flip_h, Color mod);
void art_draw_tile(const Art *art, SDL_Renderer *r, TileId tile, int x, int y);

SpriteId art_class_sprite(ClassId cls);
SpriteId art_foe_sprite(FoeSprite foe);
SpriteId art_tag_icon(Tag tag);

#endif
