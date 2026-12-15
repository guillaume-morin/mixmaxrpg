/* ============================================================================
 * app/combat_view.c -- battle scene drawing and event feedback.
 *
 * Layout (scene-local pixels, scene is 320x96 at y = VIEW_SCENE_Y):
 *   - rows 0-1: dungeon wall tiles with banners; rows 2-5: floor tiles
 *   - party on the left facing right, Warrior in front
 *   - foes on the right facing left, slot 0 in front; bosses drawn x2
 * ========================================================================== */

#include "app/combat_view.h"

#include "gfx/palette.h"
#include "sim/num.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* Top-left of each 16x16 unit, scene-local. Order: Warrior, Priest, Mage, Rogue. */
static const int ALLY_POS[CLASS_COUNT][2] = {
    { 128, 52 }, /* Warrior: front */
    {  64, 60 }, /* Priest: back */
    {  84, 38 }, /* Mage */
    { 104, 68 }, /* Rogue */
};
static const int FOE_POS[BAL_MAX_FOES][2] = {
    { 184, 52 }, { 206, 68 }, { 226, 38 }, { 250, 58 },
};
#define BOSS_SCALE 2

static bool foe_is_big(const Foe *f) {
    return f->boss;
}

static void unit_rect(const Sim *sim, Side side, int i, int *x, int *y, int *w, int *h) {
    if (side == SIDE_ALLY) {
        *x = VIEW_SCENE_X + ALLY_POS[i][0];
        *y = VIEW_SCENE_Y + ALLY_POS[i][1];
        *w = *h = 16;
        return;
    }
    const bool big = foe_is_big(&sim->run.foes[i]);
    *w = *h = big ? 16 * BOSS_SCALE : 16;
    *x = VIEW_SCENE_X + FOE_POS[i][0];
    *y = VIEW_SCENE_Y + FOE_POS[i][1] - (big ? 16 : 0);
}

/* --- Lifecycle ------------------------------------------------------------- */

void combat_view_reset(CombatView *v) {
    memset(v, 0, sizeof(*v));
}

void combat_view_banner(CombatView *v, const char *text, Color color) {
    snprintf(v->banner, sizeof(v->banner), "%s", text);
    v->banner_color = color;
    v->banner_timer = 1.8f;
}

void combat_view_update(CombatView *v, float dt) {
    v->time += dt;
    if (v->banner_timer > 0) v->banner_timer -= dt;
    for (int i = 0; i < VIEW_MAX_FLOATS; i++) {
        FloatText *f = &v->floats[i];
        if (!f->active) continue;
        f->life -= dt;
        f->y += f->vy * dt;
        f->vy *= 1.0f - 3.0f * dt;
        if (f->life <= 0) f->active = false;
    }
    for (int c = 0; c < CLASS_COUNT; c++) {
        UnitAnim *a = &v->ally[c];
        if (a->lunge > 0) a->lunge -= dt;
        if (a->flash > 0) a->flash -= dt;
    }
    for (int i = 0; i < BAL_MAX_FOES; i++) {
        UnitAnim *a = &v->foe[i];
        if (a->lunge > 0) a->lunge -= dt;
        if (a->flash > 0) a->flash -= dt;
        if (a->fade > 0) a->fade -= dt;
    }
}

/* --- Event feedback -------------------------------------------------------- */

static void spawn_float(CombatView *v, float x, float y, const char *text, Color c) {
    FloatText *slot = NULL;
    float      oldest = 1e9f;
    for (int i = 0; i < VIEW_MAX_FLOATS; i++) {
        if (!v->floats[i].active) { slot = &v->floats[i]; break; }
        if (v->floats[i].life < oldest) { oldest = v->floats[i].life; slot = &v->floats[i]; }
    }
    slot->active   = true;
    slot->x        = x - (float)font_text_width(text) * 0.5f;
    slot->y        = y;
    slot->vy       = -22.0f;
    slot->life     = slot->max_life = 0.9f;
    slot->color    = c;
    snprintf(slot->text, sizeof(slot->text), "%s", text);
}

static UnitAnim *anim_for(CombatView *v, Side side, int i) {
    if (side == SIDE_ALLY) return (i >= 0 && i < CLASS_COUNT) ? &v->ally[i] : NULL;
    return (i >= 0 && i < BAL_MAX_FOES) ? &v->foe[i] : NULL;
}

static void shake(Fx *fx, ViewOptions opts, float magnitude) {
    if (opts.screen_shake) fx_shake(fx, magnitude);
}

SoundCue combat_view_on_event(CombatView *v, Fx *fx, const Sim *sim, const SimEvent *ev,
                              ViewOptions opts) {
    char buf[48];
    int  x = 0, y = 0, w = 0, h = 0;
    if (ev->target >= 0) unit_rect(sim, ev->target_side, ev->target, &x, &y, &w, &h);
    const float cx = (float)x + (float)w * 0.5f;

    switch (ev->kind) {
    case EV_ACTION: {
        UnitAnim *a = anim_for(v, ev->actor_side, ev->actor);
        if (a) a->lunge = 0.14f;
        return CUE_NONE;
    }
    case EV_DAMAGE: {
        UnitAnim *a = anim_for(v, ev->target_side, ev->target);
        if (a) a->flash = 0.12f;
        num_format(buf, sizeof(buf), ev->amount);
        Color c = ev->target_side == SIDE_ALLY ? COL_DMG_TAKEN : COL_DMG;
        if (ev->tag >= 0 && ev->tag != TAG_CRIT) c = palette_tag_color((Tag)ev->tag);
        if (ev->crit) {
            c = COL_CRIT;
            strncat(buf, "!", sizeof(buf) - strlen(buf) - 1);
        }
        if (opts.damage_numbers) spawn_float(v, cx, (float)y - 4.0f, buf, c);
        if (ev->tag < 0 || ev->crit) {
            fx_burst(fx, cx, (float)y + (float)h * 0.5f, ev->crit ? 10 : 4, c.r, c.g, c.b, 50.0f);
        }
        if (ev->crit) shake(fx, opts, 1.5f);
        if (ev->tag == TAG_BURN || ev->tag == TAG_BLEED) return CUE_NONE;
        return ev->crit ? CUE_CRIT : CUE_HIT;
    }
    case EV_HEAL:
        if (ev->amount >= 1.0) {
            num_format(buf, sizeof(buf), ev->amount);
            if (opts.damage_numbers) spawn_float(v, cx, (float)y - 4.0f, buf, COL_HEAL);
            fx_burst(fx, cx, (float)y + 8.0f, 6, 139, 216, 125, 30.0f);
            return CUE_HEAL;
        }
        return CUE_NONE;
    case EV_ABSORB:
        return CUE_NONE;
    case EV_SHIELD:
        fx_burst(fx, cx, (float)y + 8.0f, 6, 150, 205, 250, 35.0f);
        return CUE_NONE;
    case EV_STATUS:
        if (ev->tag == TAG_BLESSING || ev->tag == TAG_MARK) {
            spawn_float(v, cx, (float)y - 10.0f, def_tag_name((Tag)ev->tag),
                        palette_tag_color((Tag)ev->tag));
        }
        return CUE_NONE;
    case EV_DIED:
        if (ev->target_side == SIDE_FOE) {
            v->foe[ev->target].fade = 0.45f;
            fx_burst(fx, cx, (float)y + (float)h * 0.5f, ev->value ? 40 : 14, 248, 240, 224, 70.0f);
            if (ev->value) shake(fx, opts, 4.0f);
            return CUE_FOE_DIED;
        }
        shake(fx, opts, 3.0f);
        snprintf(buf, sizeof(buf), "%s falls!", def_class((ClassId)ev->target)->name);
        combat_view_banner(v, buf, COL_DMG_TAKEN);
        return CUE_ALLY_DIED;
    case EV_GOLD:
        num_format(buf, sizeof(buf), ev->amount);
        {
            char g[56];
            snprintf(g, sizeof(g), "+%sg", buf);
            spawn_float(v, cx, (float)(y + h), g, COL_GOLD);
        }
        return CUE_NONE;
    case EV_WAVE_START:
        for (int i = 0; i < BAL_MAX_FOES; i++) v->foe[i] = (UnitAnim){0};
        if (ev->crit) {
            const int b = (sim->run.floor - 1) % def_boss_count();
            snprintf(buf, sizeof(buf), "BOSS: %s", def_boss(b)->name);
            combat_view_banner(v, buf, COL_DMG_TAKEN);
            return CUE_BOSS;
        }
        if (ev->value == 1) {
            snprintf(buf, sizeof(buf), "Floor %d", sim->run.floor);
            combat_view_banner(v, buf, COL_TEXT);
        }
        return CUE_NONE;
    case EV_FLOOR_CLEAR:
        return CUE_FLOOR;
    case EV_LEVEL_UP:
        snprintf(buf, sizeof(buf), "Lv %d", ev->value);
        spawn_float(v, cx, (float)y - 12.0f, buf, COL_GOLD);
        fx_burst(fx, cx, (float)y + 8.0f, 12, 246, 204, 84, 45.0f);
        return CUE_LEVEL_UP;
    case EV_RELIC:
        snprintf(buf, sizeof(buf), "Relic: %s", def_relic(ev->value)->name);
        combat_view_banner(v, buf, COL_GOLD);
        return CUE_RELIC;
    case EV_UNLOCK:
        snprintf(buf, sizeof(buf), "%s joins the party!", def_class((ClassId)ev->target)->name);
        combat_view_banner(v, buf, palette_class_text((ClassId)ev->target));
        fx_burst(fx, cx, (float)y + 8.0f, 24, 246, 204, 84, 60.0f);
        return CUE_UNLOCK;
    case EV_RUN_OVER:
        combat_view_banner(v, ev->value == RUN_END_WIPE ? "Party wiped out" : "Retreat!",
                           ev->value == RUN_END_WIPE ? COL_DMG_TAKEN : COL_TEXT);
        return CUE_NONE;
    }
    return CUE_NONE;
}

/* --- Drawing --------------------------------------------------------------- */

static void draw_backdrop(const Art *art, SDL_Renderer *r, int ox, int oy) {
    const int cols = VIEW_SCENE_W / TILE_SIZE;
    for (int c = 0; c <= cols; c++) {
        const int x = VIEW_SCENE_X + ox + c * TILE_SIZE;
        const TileId top = (c % 5 == 2) ? TILE_DUNGEON_BANNER : TILE_DUNGEON_WALL;
        art_draw_tile(art, r, top, x, VIEW_SCENE_Y + oy);
        art_draw_tile(art, r, (c % 7 == 3) ? TILE_DUNGEON_STATUE : TILE_DUNGEON_WALL, x,
                      VIEW_SCENE_Y + oy + TILE_SIZE);
        for (int row = 2; row < VIEW_SCENE_H / TILE_SIZE; row++) {
            const TileId t = ((c + row) % 3 == 0) ? TILE_FLOOR_ALT : TILE_FLOOR;
            art_draw_tile(art, r, t, x, VIEW_SCENE_Y + oy + row * TILE_SIZE);
        }
    }
    /* Shadow line where the wall meets the floor. */
    SDL_SetRenderDrawColor(r, 44, 30, 46, 120);
    const SDL_FRect line = { (float)VIEW_SCENE_X, (float)(VIEW_SCENE_Y + oy + 2 * TILE_SIZE),
                             (float)VIEW_SCENE_W, 2.0f };
    SDL_RenderFillRect(r, &line);
}

static void draw_small_bar(SDL_Renderer *r, int x, int y, int w, double frac, Color fill) {
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    SDL_SetRenderDrawColor(r, 44, 30, 46, 255);
    const SDL_FRect back = { (float)x, (float)y, (float)w, 3.0f };
    SDL_RenderFillRect(r, &back);
    SDL_SetRenderDrawColor(r, fill.r, fill.g, fill.b, 255);
    const SDL_FRect fg = { (float)x + 1, (float)y + 1, (float)((w - 2) * frac), 1.0f };
    SDL_RenderFillRect(r, &fg);
}

static void draw_status_pips(SDL_Renderer *r, const Foe *f, int x, int y) {
    const struct { bool on; Tag tag; } pips[] = {
        { f->burn_stacks > 0, TAG_BURN },
        { f->bleed_stacks > 0, TAG_BLEED },
        { f->chill_timer > 0, TAG_CHILL },
        { f->mark_timer > 0, TAG_MARK },
    };
    int px = x;
    for (size_t i = 0; i < sizeof(pips) / sizeof(pips[0]); i++) {
        if (!pips[i].on) continue;
        const Color c = palette_tag_color(pips[i].tag);
        SDL_SetRenderDrawColor(r, 44, 30, 46, 255);
        const SDL_FRect o = { (float)px, (float)y, 4.0f, 4.0f };
        SDL_RenderFillRect(r, &o);
        SDL_SetRenderDrawColor(r, c.r, c.g, c.b, 255);
        const SDL_FRect in = { (float)px + 1, (float)y + 1, 2.0f, 2.0f };
        SDL_RenderFillRect(r, &in);
        px += 5;
    }
}

static void draw_allies(const CombatView *v, const Sim *sim, const Art *art, const Fx *fx,
                        SDL_Renderer *r, int ox, int oy) {
    /* Back-to-front by y so lower units overlap higher ones. */
    int order[CLASS_COUNT] = { CLASS_MAGE, CLASS_WARRIOR, CLASS_PRIEST, CLASS_ROGUE };
    for (int k = 0; k < CLASS_COUNT; k++) {
        const int   c = order[k];
        const Ally *a = &sim->run.allies[c];
        if (!a->present) continue;
        int x, y, w, h;
        unit_rect(sim, SIDE_ALLY, c, &x, &y, &w, &h);
        x += ox;
        y += oy;
        fx_draw_shadow(fx, r, x, y + 12, 16);

        if (!a->alive) {
            art_draw_ex(art, r, art_class_sprite((ClassId)c), x, y + 2, 1, false,
                        C_RGBA(90, 80, 110, 200));
            continue;
        }
        const UnitAnim *an = &v->ally[c];
        const int lunge = an->lunge > 0 ? 3 : 0;
        const int bob   = sinf(v->time * 5.0f + (float)c * 1.7f) > 0.6f ? 1 : 0;
        const Color mod = an->flash > 0 ? C_RGB(255, 120, 120) : COL_WHITE;
        art_draw_ex(art, r, art_class_sprite((ClassId)c), x + lunge, y - bob, 1, false, mod);

        draw_small_bar(r, x, y - 5, 16, a->hp / a->stats.max_hp, COL_HP);
        if (a->shield > 0) draw_small_bar(r, x, y - 8, 16, a->shield / a->stats.max_hp, COL_SHIELD);
        if (a->bless_timer > 0) {
            art_draw(art, r, ICON_BLESSING, x + 4, y - 16, false);
        }
    }
}

static void draw_foes(const CombatView *v, const Sim *sim, const Art *art, const Fx *fx,
                      SDL_Renderer *r, int ox, int oy) {
    for (int i = BAL_MAX_FOES - 1; i >= 0; i--) {
        const Foe      *f  = &sim->run.foes[i];
        const UnitAnim *an = &v->foe[i];
        if (!f->alive && an->fade <= 0) continue;
        if (f->max_hp <= 0) continue; /* empty slot */

        int x, y, w, h;
        unit_rect(sim, SIDE_FOE, i, &x, &y, &w, &h);
        x += ox;
        y += oy;
        const EnemyDef *d = f->boss ? def_boss(f->def) : def_enemy(f->def);
        const SpriteId  s = art_foe_sprite(d->sprite);
        const int scale   = f->boss ? BOSS_SCALE : 1;

        fx_draw_shadow(fx, r, x, y + h - 4, w);
        Color mod = COL_WHITE;
        if (!f->alive) mod.a = (Uint8)(255.0f * (an->fade / 0.45f));
        else if (an->flash > 0) mod = C_RGB(255, 140, 140);
        else if (f->chill_timer > 0) mod = C_RGB(170, 210, 255);
        const int lunge = an->lunge > 0 ? -3 : 0;
        const int bob   = sinf(v->time * 4.0f + (float)i * 2.1f) > 0.5f ? 1 : 0;
        art_draw_ex(art, r, s, x + lunge, y - bob, scale, true, mod);
        if (f->boss) art_draw(art, r, SPR_CROWN, x + w / 2 - 3, y - 4 - bob, false);

        if (f->alive) {
            draw_small_bar(r, x, y - 5, w, f->hp / f->max_hp, f->boss ? COL_HP_LOW : COL_HP);
            draw_status_pips(r, f, x, y + h + 1);
        }
    }
}

static void draw_floats(const CombatView *v, const Font *font, SDL_Renderer *r) {
    for (int i = 0; i < VIEW_MAX_FLOATS; i++) {
        const FloatText *f = &v->floats[i];
        if (!f->active) continue;
        Color c = f->color;
        const float t = f->life / f->max_life;
        c.a = (Uint8)(255.0f * (t > 0.4f ? 1.0f : t / 0.4f));
        font_draw(font, r, (int)f->x, (int)f->y, f->text, c);
    }
}

void combat_view_draw(const CombatView *v, const Sim *sim, const Art *art, const Font *font,
                      const Fx *fx, SDL_Renderer *r) {
    int ox = 0, oy = 0;
    fx_shake_offset(fx, &ox, &oy);

    const SDL_Rect clip = { VIEW_SCENE_X, VIEW_SCENE_Y, VIEW_SCENE_W, VIEW_SCENE_H };
    SDL_SetRenderClipRect(r, &clip);

    draw_backdrop(art, r, ox, oy);
    draw_foes(v, sim, art, fx, r, ox, oy);
    draw_allies(v, sim, art, fx, r, ox, oy);
    fx_draw_particles(fx, r, -ox, -oy);
    draw_floats(v, font, r);
    fx_draw_vignette(fx, r, VIEW_SCENE_X + VIEW_SCENE_W / 2, VIEW_SCENE_Y + VIEW_SCENE_H / 2, 90);

    if (v->banner_timer > 0 && v->banner[0]) {
        Color c = v->banner_color;
        c.a = (Uint8)(255.0f * (v->banner_timer > 0.4f ? 1.0f : v->banner_timer / 0.4f));
        const int tw = font_text_width(v->banner);
        const int bx = VIEW_SCENE_X + (VIEW_SCENE_W - tw) / 2;
        const int by = VIEW_SCENE_Y + 20; /* below the Speed / Retreat buttons */
        SDL_SetRenderDrawColor(r, 20, 16, 40, (Uint8)(c.a * 0.7f));
        const SDL_FRect back = { (float)(bx - 6), (float)(by - 3), (float)(tw + 12), 14.0f };
        SDL_RenderFillRect(r, &back);
        font_draw(font, r, bx, by, v->banner, c);
    }

    SDL_SetRenderClipRect(r, NULL);
}
