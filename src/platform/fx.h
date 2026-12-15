#ifndef MMR_PLATFORM_FX_H
#define MMR_PLATFORM_FX_H

/* ============================================================================
 * fx -- "juice" layer: particles, screen shake, soft shadows, vignette,
 * smooth-camera state, and a global animation clock.
 *
 * All textures are generated at init (no asset files). Everything draws in
 * the renderer's internal target, camera-relative, so pixel-perfect scaling
 * is preserved.
 * ========================================================================== */

#include <SDL3/SDL.h>
#include <stdbool.h>

#define FX_MAX_PARTICLES 160

typedef struct {
    float x, y, vx, vy;
    float life, max_life;
    Uint8 r, g, b;
    int   size;
    bool  active;
} Particle;

typedef struct {
    Particle     particles[FX_MAX_PARTICLES];
    SDL_Texture *shadow;     /* 16x6 soft ellipse */
    SDL_Texture *vignette;   /* 640x360 radial darkening, centered */
    float        shake;      /* current shake magnitude in pixels */
    float        time;       /* seconds, drives tile animation */
    float        dust_timer;
    float        cam_x, cam_y;   /* smoothed camera position */
    bool         cam_valid;
} Fx;

bool fx_init(Fx *fx, SDL_Renderer *renderer);
void fx_shutdown(Fx *fx);
void fx_update(Fx *fx, float dt);

/** Spawn `count` particles at world position (x, y). */
void fx_burst(Fx *fx, float x, float y, int count, Uint8 r, Uint8 g, Uint8 b, float speed);
/** Add screen shake (magnitude in pixels; keeps the larger of old/new). */
void fx_shake(Fx *fx, float magnitude);
/** Random integer shake offset for this frame (0,0 when idle). */
void fx_shake_offset(const Fx *fx, int *ox, int *oy);

void fx_draw_shadow(const Fx *fx, SDL_Renderer *r, int x, int y, int w);
void fx_draw_particles(const Fx *fx, SDL_Renderer *r, int cam_x, int cam_y);
/** Darken edges around screen point (cx, cy). strength 0..255. */
void fx_draw_vignette(const Fx *fx, SDL_Renderer *r, int cx, int cy, Uint8 strength);

#endif
