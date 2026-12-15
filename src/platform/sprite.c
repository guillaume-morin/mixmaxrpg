/* ============================================================================
 * sprite.c -- Sprite construction and drawing.
 *
 * Both load paths converge on a single SDL_Texture creation: build an
 * SDL_Surface from RGBA byte data, hand it to SDL_CreateTextureFromSurface,
 * destroy the surface, set SDL_SCALEMODE_NEAREST.
 *
 * The pixel format passed to SDL_CreateSurfaceFrom is SDL_PIXELFORMAT_RGBA32
 * (R first byte in memory). stb_image's "4-channels" output uses the same
 * byte order, so no swap is needed in sprite_load. The procedural generators
 * in assets.c also use the same byte order via the rgba() helper there.
 *
 * Replacing SDL_PIXELFORMAT_RGBA32 with the deceptively-similar
 * SDL_PIXELFORMAT_RGBA8888 would silently break big-endian platforms.
 * ========================================================================== */

#include "platform/sprite.h"

#include "stb_image.h"

bool sprite_load(Sprite *sprite, SDL_Renderer *renderer, const char *path) {
    *sprite = (Sprite){0};

    int w = 0, h = 0, channels = 0;
    stbi_uc *pixels = stbi_load(path, &w, &h, &channels, 4);
    if (!pixels) {
        SDL_Log("Failed to load image '%s': %s", path, stbi_failure_reason());
        return false;
    }

    /* stb_image returns RGBA in memory byte order (R first). SDL_PIXELFORMAT_RGBA32
     * is defined as that exact byte order regardless of host endianness; using
     * SDL_PIXELFORMAT_RGBA8888 here would swap channels on big-endian platforms. */
    SDL_Surface *surface = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32,
                                                 pixels, w * 4);
    if (!surface) {
        SDL_Log("SDL_CreateSurfaceFrom failed: %s", SDL_GetError());
        stbi_image_free(pixels);
        return false;
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);
    stbi_image_free(pixels);

    if (!tex) {
        SDL_Log("SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);

    sprite->texture = tex;
    sprite->width   = w;
    sprite->height  = h;
    return true;
}

bool sprite_create_from_pixels(Sprite *sprite, SDL_Renderer *renderer,
                               int width, int height, const Uint32 *rgba_pixels) {
    *sprite = (Sprite){0};

    if (width <= 0 || height <= 0 || !rgba_pixels) {
        return false;
    }

    SDL_Surface *surface = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA32,
                                                 (void *)rgba_pixels, width * 4);
    if (!surface) {
        SDL_Log("SDL_CreateSurfaceFrom failed: %s", SDL_GetError());
        return false;
    }

    SDL_Texture *tex = SDL_CreateTextureFromSurface(renderer, surface);
    SDL_DestroySurface(surface);

    if (!tex) {
        SDL_Log("SDL_CreateTextureFromSurface failed: %s", SDL_GetError());
        return false;
    }

    SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);

    sprite->texture = tex;
    sprite->width   = width;
    sprite->height  = height;
    return true;
}

void sprite_destroy(Sprite *sprite) {
    if (sprite->texture) {
        SDL_DestroyTexture(sprite->texture);
    }
    *sprite = (Sprite){0};
}

void sprite_draw(const Sprite *sprite, SDL_Renderer *renderer, int x, int y) {
    const SDL_FRect dst = {
        (float)x, (float)y, (float)sprite->width, (float)sprite->height,
    };
    SDL_RenderTexture(renderer, sprite->texture, NULL, &dst);
}

void sprite_draw_region(const Sprite *sprite, SDL_Renderer *renderer,
                        int src_x, int src_y, int src_w, int src_h,
                        int dst_x, int dst_y) {
    const SDL_FRect src = { (float)src_x, (float)src_y, (float)src_w, (float)src_h };
    const SDL_FRect dst = { (float)dst_x, (float)dst_y, (float)src_w, (float)src_h };
    SDL_RenderTexture(renderer, sprite->texture, &src, &dst);
}
