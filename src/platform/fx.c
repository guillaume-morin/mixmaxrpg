/* fx.c -- particles, shake, shadows, vignette. See fx.h. Ported from adlez. */

#include "platform/fx.h"

#include <math.h>

static SDL_Texture *make_texture(SDL_Renderer *r, int w, int h, const Uint32 *px) {
    SDL_Surface *s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, (void *)px, w * 4);
    if (!s) return NULL;
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    SDL_DestroySurface(s);
    if (t) {
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    }
    return t;
}

static Uint32 black_a(Uint8 a) { return (Uint32)a << 24; }  /* RGBA bytes: 0,0,0,a */

bool fx_init(Fx *fx, SDL_Renderer *renderer) {
    *fx = (Fx){0};

    /* Shadow: 16x6 ellipse, two alpha levels for a soft edge. */
    Uint32 sh[16 * 6] = {0};
    for (int y = 0; y < 6; y++) {
        for (int x = 0; x < 16; x++) {
            const float dx = ((float)x - 7.5f) / 8.0f;
            const float dy = ((float)y - 2.5f) / 3.0f;
            const float d  = dx * dx + dy * dy;
            if (d <= 0.55f)      sh[y * 16 + x] = black_a(90);
            else if (d <= 1.0f)  sh[y * 16 + x] = black_a(45);
        }
    }
    fx->shadow = make_texture(renderer, 16, 6, sh);

    /* Vignette: 640x360, alpha ramps up beyond ~45% of the radius. */
    enum { VW = 640, VH = 360 };
    Uint32 *vg = (Uint32 *)SDL_calloc((size_t)VW * VH, sizeof(Uint32));
    if (!vg) return false;
    for (int y = 0; y < VH; y++) {
        for (int x = 0; x < VW; x++) {
            const float dx = ((float)x - VW * 0.5f) / (VW * 0.5f);
            const float dy = ((float)y - VH * 0.5f) / (VH * 0.5f);
            float d = sqrtf(dx * dx + dy * dy);
            float t = (d - 0.35f) / 0.65f;
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            vg[y * VW + x] = black_a((Uint8)(t * t * 200.0f));
        }
    }
    fx->vignette = make_texture(renderer, VW, VH, vg);
    SDL_free(vg);

    return fx->shadow && fx->vignette;
}

void fx_shutdown(Fx *fx) {
    if (fx->shadow)   SDL_DestroyTexture(fx->shadow);
    if (fx->vignette) SDL_DestroyTexture(fx->vignette);
    *fx = (Fx){0};
}

void fx_update(Fx *fx, float dt) {
    fx->time += dt;
    if (fx->shake > 0.0f) {
        fx->shake -= 14.0f * dt;
        if (fx->shake < 0.0f) fx->shake = 0.0f;
    }
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        Particle *p = &fx->particles[i];
        if (!p->active) continue;
        p->life -= dt;
        if (p->life <= 0.0f) { p->active = false; continue; }
        p->x += p->vx * dt;
        p->y += p->vy * dt;
        const float drag = 1.0f - 4.0f * dt;
        p->vx *= (drag > 0.0f ? drag : 0.0f);
        p->vy *= (drag > 0.0f ? drag : 0.0f);
    }
}

static float frand(void) { return SDL_randf(); }

void fx_burst(Fx *fx, float x, float y, int count, Uint8 r, Uint8 g, Uint8 b, float speed) {
    for (int n = 0; n < count; n++) {
        Particle *slot = NULL;
        for (int i = 0; i < FX_MAX_PARTICLES; i++) {
            if (!fx->particles[i].active) { slot = &fx->particles[i]; break; }
        }
        if (!slot) return;
        const float ang = frand() * 6.2831853f;
        const float spd = speed * (0.4f + 0.6f * frand());
        slot->x = x; slot->y = y;
        slot->vx = cosf(ang) * spd;
        slot->vy = sinf(ang) * spd;
        slot->max_life = slot->life = 0.25f + 0.3f * frand();
        slot->r = r; slot->g = g; slot->b = b;
        slot->size = (frand() < 0.35f) ? 2 : 1;
        slot->active = true;
    }
}

void fx_shake(Fx *fx, float magnitude) {
    if (magnitude > fx->shake) fx->shake = magnitude;
}

void fx_shake_offset(const Fx *fx, int *ox, int *oy) {
    *ox = *oy = 0;
    if (fx->shake < 0.5f) return;
    const int m = (int)(fx->shake + 0.5f);
    *ox = SDL_rand(2 * m + 1) - m;
    *oy = SDL_rand(2 * m + 1) - m;
}

void fx_draw_shadow(const Fx *fx, SDL_Renderer *r, int x, int y, int w) {
    const int sx = x + (w - 16) / 2;
    const SDL_FRect dst = { (float)sx, (float)y, 16.0f, 6.0f };
    SDL_RenderTexture(r, fx->shadow, NULL, &dst);
}

void fx_draw_particles(const Fx *fx, SDL_Renderer *r, int cam_x, int cam_y) {
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        const Particle *p = &fx->particles[i];
        if (!p->active) continue;
        const float k = p->life / p->max_life;
        SDL_SetRenderDrawColor(r, p->r, p->g, p->b, (Uint8)(255.0f * (k > 1.0f ? 1.0f : k)));
        const SDL_FRect rc = { floorf(p->x) - (float)cam_x, floorf(p->y) - (float)cam_y,
                               (float)p->size, (float)p->size };
        SDL_RenderFillRect(r, &rc);
    }
}

void fx_draw_vignette(const Fx *fx, SDL_Renderer *r, int cx, int cy, Uint8 strength) {
    SDL_SetTextureAlphaMod(fx->vignette, strength);
    const SDL_FRect dst = { (float)(cx - 320), (float)(cy - 180), 640.0f, 360.0f };
    SDL_RenderTexture(r, fx->vignette, NULL, &dst);
}
