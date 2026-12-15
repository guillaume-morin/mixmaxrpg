/* ============================================================================
 * gfx/art.c -- builds textures from string art, loads the adlez tileset.
 * ========================================================================== */

#include "gfx/art.h"

#include "gfx/art_data.h"

#include <stdio.h>
#include <string.h>

/* Same byte-order rule as adlez assets.c: bytes in memory R,G,B,A to match
 * SDL_PIXELFORMAT_RGBA32 on little-endian. */
static Uint32 rgba(Uint8 r, Uint8 g, Uint8 b, Uint8 a) {
    return (Uint32)r | ((Uint32)g << 8) | ((Uint32)b << 16) | ((Uint32)a << 24);
}

static bool build_sprite(Sprite *out, SDL_Renderer *renderer, const SpriteArt *art) {
    const int w = (int)strlen(art->rows[0]);
    const int h = art->height;
    Uint32 *px = (Uint32 *)SDL_calloc((size_t)w * h, sizeof(Uint32));
    if (!px) return false;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            Uint8 c[3];
            if (art_data_palette(art->rows[y][x], c)) px[y * w + x] = rgba(c[0], c[1], c[2], 255);
        }
    }
    const bool ok = sprite_create_from_pixels(out, renderer, w, h, px);
    SDL_free(px);
    if (ok) SDL_SetTextureBlendMode(out->texture, SDL_BLENDMODE_BLEND);
    return ok;
}

bool art_init(Art *art, SDL_Renderer *renderer, const char *asset_dir) {
    memset(art, 0, sizeof(*art));
    if (art_data_sprite_count() != SPR_COUNT) {
        SDL_Log("art: art_data has %d sprites, SpriteId expects %d", art_data_sprite_count(),
                SPR_COUNT);
        return false;
    }
    for (int i = 0; i < SPR_COUNT; i++) {
        if (!build_sprite(&art->sprites[i], renderer, art_data_sprite(i))) {
            art_shutdown(art);
            return false;
        }
    }

    char path[512];
    snprintf(path, sizeof(path), "%s/sprites/tileset.png", asset_dir);
    art->has_tileset = sprite_load(&art->tileset, renderer, path);
    if (!art->has_tileset) SDL_Log("art: %s missing, using flat-colour backdrop", path);
    return true;
}

void art_shutdown(Art *art) {
    for (int i = 0; i < SPR_COUNT; i++) sprite_destroy(&art->sprites[i]);
    sprite_destroy(&art->tileset);
    art->has_tileset = false;
}

int art_width(const Art *art, SpriteId id) {
    return art->sprites[id].width;
}

int art_height(const Art *art, SpriteId id) {
    return art->sprites[id].height;
}

void art_draw_ex(const Art *art, SDL_Renderer *r, SpriteId id, int x, int y, int scale,
                 bool flip_h, Color mod) {
    const Sprite *s = &art->sprites[id];
    if (!s->texture) return;
    if (scale < 1) scale = 1;
    SDL_SetTextureColorMod(s->texture, mod.r, mod.g, mod.b);
    SDL_SetTextureAlphaMod(s->texture, mod.a);
    const SDL_FRect dst = { (float)x, (float)y, (float)(s->width * scale),
                            (float)(s->height * scale) };
    SDL_RenderTextureRotated(r, s->texture, NULL, &dst, 0.0, NULL,
                             flip_h ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
}

void art_draw(const Art *art, SDL_Renderer *r, SpriteId id, int x, int y, bool flip_h) {
    art_draw_ex(art, r, id, x, y, 1, flip_h, COL_WHITE);
}

/* (column, row) of each TileId in the adlez tileset; flat fallback colour. */
static const struct {
    int   col, row;
    Uint8 fr, fg, fb;
} TILES[TILE_COUNT] = {
    [TILE_DUNGEON_WALL]   = { 7, 0,  90, 105, 136 },
    [TILE_DUNGEON_BANNER] = { 3, 4,  90, 105, 136 },
    [TILE_DUNGEON_STATUE] = { 5, 4,  90, 105, 136 },
    [TILE_FLOOR]          = { 6, 0, 234, 165, 108 },
    [TILE_FLOOR_ALT]      = { 6, 4, 224, 155, 100 },
};

void art_draw_tile(const Art *art, SDL_Renderer *r, TileId tile, int x, int y) {
    if (art->has_tileset) {
        sprite_draw_region(&art->tileset, r, TILES[tile].col * TILE_SIZE,
                           TILES[tile].row * TILE_SIZE, TILE_SIZE, TILE_SIZE, x, y);
        return;
    }
    SDL_SetRenderDrawColor(r, TILES[tile].fr, TILES[tile].fg, TILES[tile].fb, 255);
    const SDL_FRect rc = { (float)x, (float)y, TILE_SIZE, TILE_SIZE };
    SDL_RenderFillRect(r, &rc);
}

SpriteId art_class_sprite(ClassId cls) {
    switch (cls) {
    case CLASS_WARRIOR: return SPR_WARRIOR;
    case CLASS_PRIEST:  return SPR_PRIEST;
    case CLASS_MAGE:    return SPR_MAGE;
    case CLASS_ROGUE:   return SPR_ROGUE;
    case CLASS_COUNT:
    default:            return SPR_WARRIOR;
    }
}

SpriteId art_foe_sprite(FoeSprite foe) {
    switch (foe) {
    case FOE_SPRITE_SLIME:    return SPR_SLIME;
    case FOE_SPRITE_BAT:      return SPR_BAT;
    case FOE_SPRITE_GOBLIN:   return SPR_GOBLIN;
    case FOE_SPRITE_SKELETON: return SPR_SKELETON;
    case FOE_SPRITE_COUNT:
    default:                  return SPR_SLIME;
    }
}

SpriteId art_tag_icon(Tag tag) {
    if ((int)tag < 0 || tag >= TAG_COUNT) return ICON_POINT;
    return (SpriteId)(ICON_TAUNT + (int)tag);
}
