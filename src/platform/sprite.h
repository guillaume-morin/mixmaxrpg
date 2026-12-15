#ifndef MMR_PLATFORM_SPRITE_H
#define MMR_PLATFORM_SPRITE_H

/* ============================================================================
 * sprite -- thin wrapper around an SDL_Texture with width / height cached.
 *
 * Two construction paths:
 *   - sprite_load:                from a PNG file on disk (via stb_image).
 *   - sprite_create_from_pixels:  from an in-memory RGBA buffer. Used by the
 *                                 procedural generators in assets.c, and by
 *                                 anyone building a sprite from raw bytes.
 *
 * Both paths set nearest-neighbor filtering so pixel art stays crisp at any
 * scale, and both expect bytes in memory order R, G, B, A (matching
 * SDL_PIXELFORMAT_RGBA32 on little-endian).
 *
 * Ported from adlez (platform layer), unchanged.
 * ========================================================================== */

#include <SDL3/SDL.h>
#include <stdbool.h>

/**
 * A loaded sprite: a GPU texture plus cached integer dimensions.
 *
 * Sprite is the unit of texture ownership. The same Sprite can be drawn many
 * times (e.g. a tileset Sprite is drawn once per visible tile) -- callers
 * just pass a sub-rectangle to sprite_draw_region.
 */
typedef struct {
    SDL_Texture *texture;
    int          width;
    int          height;
} Sprite;

/**
 * Decode a PNG (or any format stb_image supports) from disk into a Sprite.
 *
 * The file must be RGBA (or be convertible by stb_image). Nearest-neighbor
 * scaling is set on the resulting texture so pixel art stays sharp.
 *
 * @param path  Filesystem path. Use forward slashes; SDL handles platform.
 * @return      true on success; on failure the Sprite is left zero-init.
 */
bool sprite_load(Sprite *sprite, SDL_Renderer *renderer, const char *path);

/**
 * Build a Sprite from an in-memory RGBA pixel buffer.
 *
 * The buffer is interpreted as `width * height` Uint32 pixels in memory byte
 * order R, G, B, A. This matches SDL_PIXELFORMAT_RGBA32. The caller retains
 * ownership of `rgba_pixels` -- this function copies what it needs.
 *
 * Used by the procedural generators in assets.c, and useful for any
 * runtime-generated texture (font atlas, particle texture, etc.).
 */
bool sprite_create_from_pixels(Sprite *sprite, SDL_Renderer *renderer,
                               int width, int height, const Uint32 *rgba_pixels);

/**
 * Destroy the GPU texture and zero the struct. Safe to call on an already
 * zero-init Sprite.
 */
void sprite_destroy(Sprite *sprite);

/**
 * Draw the entire sprite at integer (x, y) on the current renderer target.
 */
void sprite_draw(const Sprite *sprite, SDL_Renderer *renderer, int x, int y);

/**
 * Draw a sub-rectangle of the sprite. The workhorse for sprite-sheet-based
 * animation: pick a frame's (src_x, src_y, src_w, src_h) and draw it at
 * (dst_x, dst_y). Used by tilemap_draw and entity_render.
 */
void sprite_draw_region(const Sprite *sprite, SDL_Renderer *renderer,
                        int src_x, int src_y, int src_w, int src_h,
                        int dst_x, int dst_y);

#endif
