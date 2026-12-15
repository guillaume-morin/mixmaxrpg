#ifndef MMR_PLATFORM_RENDERER_H
#define MMR_PLATFORM_RENDERER_H

/* ============================================================================
 * platform/renderer.h -- SDL3 window, internal render target, pixel-perfect
 * scaling. Ported from adlez.
 *
 * Everything draws into a fixed 320x180 offscreen texture (the "internal
 * target"), integer-scaled to the window with letterboxing and
 * nearest-neighbour filtering. 320x180 is 16:9 and scales exactly x6 to
 * 1920x1080, x4 to 1280x720.
 *
 * Addition vs adlez: the renderer remembers the scale/offset it used to
 * present the last frame, so mouse coordinates can be mapped back to
 * internal pixels (renderer_window_to_internal).
 * ========================================================================== */

#include <SDL3/SDL.h>
#include <stdbool.h>

#define RENDER_INTERNAL_W 320
#define RENDER_INTERNAL_H 180

typedef struct {
    SDL_Window   *window;
    SDL_Renderer *renderer;
    SDL_Texture  *target;
    int           window_w;
    int           window_h;
    int           output_w;       /**< window size in render pixels (HiDPI-aware), */
    int           output_h;       /**< measured when presenting, never mid-frame  */
    int           present_scale;  /**< integer scale used last frame */
    int           present_x;      /**< letterbox offset, window pixels */
    int           present_y;
} Renderer;

bool renderer_init(Renderer *r, const char *title, int initial_scale);
void renderer_shutdown(Renderer *r);

/** All draws after this land on the internal 320x180 target. */
void renderer_begin_frame(Renderer *r);
/** Blit the target to the window (integer scale + letterbox) and present. */
void renderer_end_frame(Renderer *r);

void renderer_clear(Renderer *r, Uint8 red, Uint8 green, Uint8 blue);
void renderer_fill_rect(Renderer *r, int x, int y, int w, int h,
                        Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha);

/**
 * Map a window-space point (e.g. mouse position) to internal pixels.
 * Returns false if the point is in the letterbox bars.
 */
bool renderer_window_to_internal(const Renderer *r, float wx, float wy, int *ix, int *iy);

/** Read the internal target into an RGBA PNG (debug screenshots). */
bool renderer_save_screenshot(Renderer *r, const char *path);

#endif
