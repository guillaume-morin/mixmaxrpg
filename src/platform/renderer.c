/* ============================================================================
 * platform/renderer.c -- pixel-perfect rendering pipeline. Ported from adlez.
 *
 *   1. begin_frame sets the render target to the internal 320x180 texture.
 *   2. end_frame switches back to the window, clears it black (letterbox),
 *      computes scale = min(ww / 320, wh / 180) (integer), blits centred,
 *      presents. VSYNC paces the main loop.
 * ========================================================================== */

#include "platform/renderer.h"

#include "stb_image_write.h"

bool renderer_init(Renderer *r, const char *title, int initial_scale) {
    *r = (Renderer){0};
    if (initial_scale < 1) initial_scale = 1;

    const int win_w = RENDER_INTERNAL_W * initial_scale;
    const int win_h = RENDER_INTERNAL_H * initial_scale;

    if (!SDL_CreateWindowAndRenderer(title, win_w, win_h, SDL_WINDOW_RESIZABLE,
                                     &r->window, &r->renderer)) {
        SDL_Log("SDL_CreateWindowAndRenderer failed: %s", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(r->renderer, 1);
    SDL_SetRenderDrawBlendMode(r->renderer, SDL_BLENDMODE_BLEND);

    r->target = SDL_CreateTexture(r->renderer, SDL_PIXELFORMAT_RGBA8888,
                                  SDL_TEXTUREACCESS_TARGET,
                                  RENDER_INTERNAL_W, RENDER_INTERNAL_H);
    if (!r->target) {
        SDL_Log("SDL_CreateTexture (target) failed: %s", SDL_GetError());
        SDL_DestroyRenderer(r->renderer);
        SDL_DestroyWindow(r->window);
        *r = (Renderer){0};
        return false;
    }
    SDL_SetTextureScaleMode(r->target, SDL_SCALEMODE_NEAREST);

    r->window_w      = win_w;
    r->window_h      = win_h;
    r->present_scale = initial_scale;
    if (!SDL_GetCurrentRenderOutputSize(r->renderer, &r->output_w, &r->output_h)) {
        r->output_w = win_w;
        r->output_h = win_h;
    }
    return true;
}

void renderer_shutdown(Renderer *r) {
    if (r->target)   SDL_DestroyTexture(r->target);
    if (r->renderer) SDL_DestroyRenderer(r->renderer);
    if (r->window)   SDL_DestroyWindow(r->window);
    *r = (Renderer){0};
}

void renderer_begin_frame(Renderer *r) {
    SDL_SetRenderTarget(r->renderer, r->target);
}

void renderer_end_frame(Renderer *r) {
    SDL_SetRenderTarget(r->renderer, NULL);
    SDL_SetRenderDrawColor(r->renderer, 0, 0, 0, 255);
    SDL_RenderClear(r->renderer);

    /* Output size in render pixels (handles HiDPI windows correctly). */
    /* Must be read while the WINDOW is the target: during the frame the
     * "current output" is the 320x180 texture. */
    int ow = 0, oh = 0;
    SDL_GetCurrentRenderOutputSize(r->renderer, &ow, &oh);
    SDL_GetWindowSize(r->window, &r->window_w, &r->window_h);
    r->output_w = ow;
    r->output_h = oh;

    int scale_x = ow / RENDER_INTERNAL_W;
    int scale_y = oh / RENDER_INTERNAL_H;
    int scale   = scale_x < scale_y ? scale_x : scale_y;
    if (scale < 1) scale = 1;

    const int draw_w = RENDER_INTERNAL_W * scale;
    const int draw_h = RENDER_INTERNAL_H * scale;
    r->present_scale = scale;
    r->present_x     = (ow - draw_w) / 2;
    r->present_y     = (oh - draw_h) / 2;

    const SDL_FRect dst = { (float)r->present_x, (float)r->present_y,
                            (float)draw_w, (float)draw_h };
    SDL_RenderTexture(r->renderer, r->target, NULL, &dst);
    SDL_RenderPresent(r->renderer);
}

void renderer_clear(Renderer *r, Uint8 red, Uint8 green, Uint8 blue) {
    SDL_SetRenderDrawColor(r->renderer, red, green, blue, 255);
    SDL_RenderClear(r->renderer);
}

void renderer_fill_rect(Renderer *r, int x, int y, int w, int h,
                        Uint8 red, Uint8 green, Uint8 blue, Uint8 alpha) {
    SDL_SetRenderDrawColor(r->renderer, red, green, blue, alpha);
    const SDL_FRect rect = { (float)x, (float)y, (float)w, (float)h };
    SDL_RenderFillRect(r->renderer, &rect);
}

bool renderer_window_to_internal(const Renderer *r, float wx, float wy, int *ix, int *iy) {
    /* Mouse events are in window points; output may be in pixels (HiDPI).
     * Uses the sizes cached by renderer_end_frame: querying SDL here would
     * return the size of the internal target while a frame is being drawn
     * (that bug sent every click to the top-left corner). */
    const float density = r->window_w > 0 ? (float)r->output_w / (float)r->window_w : 1.0f;
    const float px = wx * density - (float)r->present_x;
    const float py = wy * density - (float)r->present_y;
    const int   s  = r->present_scale > 0 ? r->present_scale : 1;
    *ix = (int)(px / (float)s);
    *iy = (int)(py / (float)s);
    return px >= 0 && py >= 0 && *ix < RENDER_INTERNAL_W && *iy < RENDER_INTERNAL_H;
}

bool renderer_save_screenshot(Renderer *r, const char *path) {
    SDL_Surface *surf = SDL_RenderReadPixels(r->renderer, NULL);
    if (!surf) return false;
    SDL_Surface *rgba = SDL_ConvertSurface(surf, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(surf);
    if (!rgba) return false;
    const int ok = stbi_write_png(path, rgba->w, rgba->h, 4, rgba->pixels, rgba->pitch);
    SDL_DestroySurface(rgba);
    return ok != 0;
}
