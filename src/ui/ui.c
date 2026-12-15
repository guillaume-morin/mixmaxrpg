/* ============================================================================
 * ui/ui.c -- immediate-mode widgets. See ui.h.
 *
 * Visual language:
 *   - windows: vertical blue gradient, 1 px dark outline, 1 px light frame
 *     (Secret of Mana menus)
 *   - buttons: wood-coloured slabs with a light top edge and dark bottom
 *     edge; pressed buttons shift down 1 px
 * ========================================================================== */

#include "ui/ui.h"

#include "platform/renderer.h"

#include <stdio.h>
#include <string.h>

Rect rect_make(int x, int y, int w, int h) {
    return (Rect){ x, y, w, h };
}

Rect rect_inset(Rect r, int by) {
    return (Rect){ r.x + by, r.y + by, r.w - 2 * by, r.h - 2 * by };
}

bool rect_contains(Rect r, int x, int y) {
    return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h;
}

void ui_init(Ui *ui, SDL_Renderer *r, const Font *font, const Art *art) {
    memset(ui, 0, sizeof(*ui));
    ui->r    = r;
    ui->font = font;
    ui->art  = art;
}

static bool rect_equal(Rect a, Rect b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

static bool rect_inside(Rect inner, Rect outer) {
    return inner.x >= outer.x && inner.y >= outer.y && inner.x + inner.w <= outer.x + outer.w &&
           inner.y + inner.h <= outer.y + outer.h;
}

/*
 * Spatial navigation: among last frame's widgets, pick the nearest one in
 * the pressed direction. Distance along the direction counts once; the
 * sideways offset counts more, and much more when the two rects do not
 * overlap sideways, so "down" prefers the widget straight below.
 * Candidates must lie in a cone around the direction (sideways offset at
 * most 1.5x the distance) unless they overlap sideways; only when nothing
 * is in the cone does the nearest widget anywhere in that half win, so the
 * focus never gets stuck.
 */
static void move_focus(Ui *ui, UiNav nav) {
    if (!ui->has_focus) return;
    const int dx = nav == NAV_LEFT ? -1 : (nav == NAV_RIGHT ? 1 : 0);
    const int dy = nav == NAV_UP ? -1 : (nav == NAV_DOWN ? 1 : 0);
    const Rect f  = ui->focus;
    const int  cx = f.x + f.w / 2, cy = f.y + f.h / 2;

    int  best = -1, fallback = -1;
    long best_score = 0, fallback_score = 0;
    for (int i = 0; i < ui->prev.count; i++) {
        const Rect r = ui->prev.items[i];
        if (rect_equal(r, f)) continue;
        const int ix = r.x + r.w / 2, iy = r.y + r.h / 2;
        const int primary = dx ? (ix - cx) * dx : (iy - cy) * dy;
        if (primary <= 0) continue;
        const int  side    = dx ? (iy > cy ? iy - cy : cy - iy) : (ix > cx ? ix - cx : cx - ix);
        const bool overlap = dx ? (r.y < f.y + f.h && f.y < r.y + r.h)
                                : (r.x < f.x + f.w && f.x < r.x + r.w);
        const long score   = primary + (long)side * (overlap ? 1 : 4);
        const bool in_cone = overlap || side * 2 <= primary * 3;
        if (in_cone && (best < 0 || score < best_score)) {
            best       = i;
            best_score = score;
        }
        if (fallback < 0 || score < fallback_score) {
            fallback       = i;
            fallback_score = score;
        }
    }
    if (best < 0) best = fallback;
    if (best >= 0) ui->focus = ui->prev.items[best];
}

void ui_begin_frame(Ui *ui, int mx, int my, bool inside, bool pressed, bool down, UiNav nav,
                    bool activate) {
    ui->mouse_moved  = inside && (mx != ui->last_mx || my != ui->last_my);
    ui->last_mx      = mx;
    ui->last_my      = my;
    ui->mx           = mx;
    ui->my           = my;
    ui->mouse_inside = inside;
    ui->pressed      = pressed;
    ui->down         = down;
    ui->consumed     = false;
    ui->has_modal    = false;
    ui->tooltip_set  = false;
    ui->activate     = activate;
    ui->ticks        = SDL_GetTicks();

    if (ui->mouse_moved || pressed) ui->keyboard_mode = false;
    if (nav != NAV_NONE || activate) {
        /* First key press only reveals the focus; the next ones move it. */
        if (ui->keyboard_mode) move_focus(ui, nav);
        else if (nav != NAV_NONE) ui->activate = false;
        ui->keyboard_mode = true;
    }
    ui->cur.count     = 0;
    ui->has_preferred = false;
}

void ui_set_modal(Ui *ui, Rect r) {
    ui->has_modal = true;
    ui->modal     = r;
}

void ui_prefer_focus(Ui *ui, Rect r) {
    ui->has_preferred = true;
    ui->preferred     = r;
}

bool ui_hover(const Ui *ui, Rect r) {
    if (!ui->mouse_inside) return false;
    if (ui->has_modal && !rect_contains(ui->modal, ui->mx, ui->my)) return false;
    return rect_contains(r, ui->mx, ui->my);
}

bool ui_focusable(Ui *ui, Rect r) {
    if (ui->has_modal && !rect_inside(r, ui->modal)) return false;
    bool known = false;
    for (int i = 0; i < ui->cur.count && !known; i++) known = rect_equal(ui->cur.items[i], r);
    if (!known && ui->cur.count < UI_MAX_FOCUS) ui->cur.items[ui->cur.count++] = r;
    /* The mouse drives the focus too, so switching device never surprises. */
    if (ui->mouse_moved && ui_hover(ui, r)) {
        ui->has_focus = true;
        ui->focus     = r;
    }
    return ui->has_focus && rect_equal(ui->focus, r);
}

bool ui_focused(const Ui *ui, Rect r) {
    return ui->keyboard_mode && ui->has_focus && rect_equal(ui->focus, r);
}

bool ui_clicked(Ui *ui, Rect r) {
    const bool focused = ui_focusable(ui, r);
    if (ui->consumed) return false;
    const bool by_mouse = ui->pressed && ui_hover(ui, r);
    const bool by_key   = ui->activate && focused;
    if (!by_mouse && !by_key) return false;
    ui->consumed = true;
    return true;
}

/* --- Drawing primitives ---------------------------------------------------- */

void ui_fill(Ui *ui, Rect r, Color c) {
    SDL_SetRenderDrawColor(ui->r, c.r, c.g, c.b, c.a);
    const SDL_FRect f = { (float)r.x, (float)r.y, (float)r.w, (float)r.h };
    SDL_RenderFillRect(ui->r, &f);
}

void ui_frame(Ui *ui, Rect r, Color c) {
    SDL_SetRenderDrawColor(ui->r, c.r, c.g, c.b, c.a);
    const SDL_FRect f = { (float)r.x, (float)r.y, (float)r.w, (float)r.h };
    SDL_RenderRect(ui->r, &f);
}

static Color lerp_color(Color a, Color b, float t) {
    return C_RGBA((Uint8)(a.r + (b.r - a.r) * t), (Uint8)(a.g + (b.g - a.g) * t),
                  (Uint8)(a.b + (b.b - a.b) * t), (Uint8)(a.a + (b.a - a.a) * t));
}

void ui_panel(Ui *ui, Rect r, PanelStyle style) {
    switch (style) {
    case PANEL_WINDOW: {
        /* Gradient in 4 px bands: banding is part of the 16-bit look. */
        for (int y = 0; y < r.h; y += 4) {
            const float t = r.h > 1 ? (float)y / (float)(r.h - 1) : 0.0f;
            const int   h = (y + 4 <= r.h) ? 4 : r.h - y;
            ui_fill(ui, rect_make(r.x, r.y + y, r.w, h), lerp_color(COL_WIN_TOP, COL_WIN_BOTTOM, t));
        }
        ui_frame(ui, r, COL_OUTLINE);
        ui_frame(ui, rect_inset(r, 1), COL_WIN_BORDER);
        ui_fill(ui, rect_make(r.x + 2, r.y + r.h - 3, r.w - 4, 1), COL_WIN_SHADE);
        break;
    }
    case PANEL_INSET:
        ui_fill(ui, r, C_RGBA(20, 18, 48, 200));
        ui_frame(ui, r, C_RGBA(12, 10, 30, 255));
        break;
    case PANEL_CARD:
        ui_fill(ui, r, C_RGBA(36, 48, 120, 255));
        ui_frame(ui, r, COL_OUTLINE);
        ui_frame(ui, rect_inset(r, 1), COL_WIN_SHADE);
        break;
    }
}

void ui_text(Ui *ui, int x, int y, const char *text, Color c) {
    font_draw(ui->font, ui->r, x, y, text, c);
}

void ui_text_centered(Ui *ui, Rect r, const char *text, Color c) {
    const int w = font_text_width(text);
    font_draw(ui->font, ui->r, r.x + (r.w - w) / 2, r.y + (r.h - 7) / 2, text, c);
}

void ui_text_right(Ui *ui, int right_x, int y, const char *text, Color c) {
    font_draw(ui->font, ui->r, right_x - font_text_width(text), y, text, c);
}

int ui_text_wrapped(Ui *ui, int x, int y, int max_w, const char *text, Color c) {
    return font_draw_wrapped(ui->font, ui->r, x, y, max_w, text, c);
}

void ui_bar(Ui *ui, Rect r, float fraction, Color fill, Color back) {
    if (fraction < 0) fraction = 0;
    if (fraction > 1) fraction = 1;
    ui_fill(ui, r, COL_OUTLINE);
    const Rect in = rect_inset(r, 1);
    ui_fill(ui, in, back);
    const int w = (int)((float)in.w * fraction + 0.5f);
    if (w > 0) {
        ui_fill(ui, rect_make(in.x, in.y, w, in.h), fill);
        /* 1 px highlight on top of the fill. */
        Color hi = lerp_color(fill, COL_WHITE, 0.35f);
        ui_fill(ui, rect_make(in.x, in.y, w, 1), hi);
    }
}

void ui_icon(Ui *ui, SpriteId icon, int x, int y) {
    art_draw(ui->art, ui->r, icon, x, y, false);
}

int ui_key_hint_width(const char *key) {
    return font_text_width(key) + 2 * FONT_ADVANCE;
}

void ui_key_hint(Ui *ui, int x, int y, const char *key, bool enabled) {
    char buf[24];
    snprintf(buf, sizeof(buf), "[%s]", key);
    ui_text(ui, x, y, buf, enabled ? COL_GOLD : COL_TEXT_DIM);
}

bool ui_button(Ui *ui, Rect r, const char *label, bool enabled) {
    /* Always register (a disabled button can be focused to read why). */
    const bool activated = ui_clicked(ui, r);
    const bool clicked   = enabled && activated;
    const bool hover     = enabled && (ui_hover(ui, r) || ui_focused(ui, r));
    const bool held      = enabled && ui_hover(ui, r) && ui->down;

    Color face = COL_BTN;
    if (!enabled)  face = COL_BTN_OFF;
    else if (held) face = COL_BTN_DOWN;
    else if (hover) face = COL_BTN_HOVER;

    const int dy = held ? 1 : 0;
    ui_fill(ui, r, COL_OUTLINE);
    const Rect in = rect_make(r.x + 1, r.y + 1 + dy, r.w - 2, r.h - 2 - dy);
    ui_fill(ui, in, face);
    if (!held) {
        ui_fill(ui, rect_make(in.x, in.y, in.w, 1), enabled ? COL_BTN_HILITE : COL_WIN_SHADE);
        ui_fill(ui, rect_make(in.x, in.y + in.h - 1, in.w, 1), lerp_color(face, COL_OUTLINE, 0.5f));
    }
    ui_text_centered(ui, rect_make(r.x, r.y + dy, r.w, r.h), label,
                     enabled ? COL_TEXT : COL_TEXT_DIM);
    return clicked;
}

void ui_tooltip(Ui *ui, Rect r, const char *title, const char *body, Color title_color) {
    const bool by_key = ui_focused(ui, r);
    if (!by_key && (ui->keyboard_mode || !ui_hover(ui, r))) return;
    ui->tooltip_by_key = by_key;
    ui->tooltip_anchor = r;
    ui->tooltip_set = true;
    snprintf(ui->tooltip_title, sizeof(ui->tooltip_title), "%s", title ? title : "");
    snprintf(ui->tooltip_body, sizeof(ui->tooltip_body), "%s", body ? body : "");
    ui->tooltip_color = title_color;
}

/* Gold frame around the focused widget, gently pulsing. */
static void draw_focus(Ui *ui) {
    const Rect  f     = ui->focus;
    const float pulse = (float)((ui->ticks / 120) % 6) / 5.0f; /* 0..1 sawtooth, stepped */
    const Uint8 a     = (Uint8)(170 + 85 * (pulse < 0.5f ? pulse * 2 : (1 - pulse) * 2));
    ui_frame(ui, rect_make(f.x - 1, f.y - 1, f.w + 2, f.h + 2), C_RGBA(246, 204, 84, a));
    ui_frame(ui, rect_make(f.x - 2, f.y - 2, f.w + 4, f.h + 4), C_RGBA(44, 30, 46, a));
}

static void settle_focus(Ui *ui) {
    bool found = false;
    for (int i = 0; i < ui->cur.count && !found; i++) found = rect_equal(ui->cur.items[i], ui->focus);
    if (!ui->has_focus || !found) {
        /* The focused widget is gone (new screen): pick a sensible one. */
        if (ui->has_preferred) {
            ui->focus     = ui->preferred;
            ui->has_focus = true;
        } else if (ui->cur.count > 0) {
            ui->focus     = ui->cur.items[0];
            ui->has_focus = true;
        } else {
            ui->has_focus = false;
        }
        found = false; /* takes effect next frame */
    }
    ui->prev = ui->cur;
    if (found && ui->keyboard_mode) draw_focus(ui);
}

void ui_end_frame(Ui *ui) {
    settle_focus(ui);
    if (!ui->tooltip_set) return;

    const int max_w = 150;
    const int lines = font_draw_wrapped(NULL, NULL, 0, 0, max_w, ui->tooltip_body, COL_TEXT);
    const int has_title = ui->tooltip_title[0] != '\0';
    const int has_body  = ui->tooltip_body[0] != '\0';
    int w = font_text_width(ui->tooltip_title);
    if (has_body) {
        const int bw = lines > 1 ? max_w : font_text_width(ui->tooltip_body);
        if (bw > w) w = bw;
    }
    const int h = 6 + (has_title ? FONT_LINE_H : 0) + (has_body ? lines * FONT_LINE_H : 0);
    /* Keyboard: next to the focused widget (below it, or above if no room). */
    const Rect a  = ui->tooltip_anchor;
    const int  ax = ui->tooltip_by_key ? a.x + a.w / 2 : ui->mx;
    const int  ay = ui->tooltip_by_key ? a.y + a.h - 6 : ui->my;
    Rect box = rect_make(ax + 8, ay + 8, w + 8, h);
    if (ui->tooltip_by_key && box.y + box.h > RENDER_INTERNAL_H - 1) box.y = a.y - box.h - 3;
    if (box.x + box.w > RENDER_INTERNAL_W - 1) box.x = ax - box.w - 4;
    if (box.y + box.h > RENDER_INTERNAL_H - 1) box.y = RENDER_INTERNAL_H - 1 - box.h;
    if (box.x < 1) box.x = 1;
    if (box.y < 1) box.y = 1;

    ui_fill(ui, box, C_RGB(16, 14, 40));
    ui_frame(ui, box, COL_WIN_BORDER);
    int y = box.y + 3;
    if (has_title) {
        ui_text(ui, box.x + 4, y, ui->tooltip_title, ui->tooltip_color);
        y += FONT_LINE_H;
    }
    if (has_body) ui_text_wrapped(ui, box.x + 4, y, max_w, ui->tooltip_body, COL_TEXT);
}
