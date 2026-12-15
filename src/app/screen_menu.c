/* ============================================================================
 * app/screen_menu.c -- title screen.
 *
 *   +--------------------------------------------------------------+
 *   |                        MinMaxRPG                             |
 *   |                  a party-based incremental                   |
 *   |               +-----------------------------+                |
 *   |               |           Play              |  -> slot screen |
 *   |               |          Options            |  -> options     |
 *   |               |           Quit              |                |
 *   |               +-----------------------------+                |
 *   |                   (party idling on the floor)                |
 *   |  [Arrows] Move  [Space] Select                               |
 *   +--------------------------------------------------------------+
 * ========================================================================== */

#include "app/screens.h"

#include <math.h>

#define TITLE       "MinMaxRPG"
#define TITLE_SCALE 3

static void draw_title(App *app) {
    const int w = (int)(sizeof(TITLE) - 1) * FONT_ADVANCE * TITLE_SCALE;
    const int x = (RENDER_INTERNAL_W - w) / 2;
    ui_fill(&app->ui, rect_make(0, 12, RENDER_INTERNAL_W, 44), C_RGBA(10, 8, 24, 150));
    font_draw_scaled(&app->font, app->ui.r, x, 16, TITLE, COL_GOLD, TITLE_SCALE);
    ui_text_centered(&app->ui, rect_make(0, 44, RENDER_INTERNAL_W, 10), "a party-based incremental",
                     COL_TEXT);
}

/* The whole party idles on the floor: a preview of the game. */
static void draw_party(App *app) {
    const float t = app->view.time;
    for (int c = 0; c < CLASS_COUNT; c++) {
        const int x   = 112 + c * 26;
        const int bob = sinf(t * 4.0f + (float)c * 1.3f) > 0.6f ? 1 : 0;
        fx_draw_shadow(&app->fx, app->ui.r, x, 152, 16);
        art_draw(&app->art, app->ui.r, art_class_sprite((ClassId)c), x, 140 - bob, false);
    }
    const int bob = sinf(t * 3.0f) > 0.5f ? 1 : 0;
    fx_draw_shadow(&app->fx, app->ui.r, 236, 152, 16);
    art_draw(&app->art, app->ui.r, SPR_SLIME, 236, 140 - bob, true);
}

void screen_menu_frame(App *app) {
    Ui *ui = &app->ui;
    screens_draw_backdrop(app, 60);
    draw_title(app);
    draw_party(app);

    const Rect win       = rect_make(108, 64, 104, 66);
    const Rect b_play    = rect_make(win.x + 8, win.y + 6, win.w - 16, 16);
    const Rect b_options = rect_make(win.x + 8, win.y + 25, win.w - 16, 16);
    const Rect b_quit    = rect_make(win.x + 8, win.y + 44, win.w - 16, 16);
    ui_panel(ui, win, PANEL_WINDOW);
    ui_prefer_focus(ui, b_play);

    if (ui_button(ui, b_play, "Play", true)) {
        app_play(app, CUE_CLICK);
        app->delete_armed = -1;
        app->screen       = SCREEN_SLOTS;
        return;
    }
    ui_tooltip(ui, b_play, "Play", "Choose one of the 3 save slots: continue, start or delete.",
               COL_TEXT);

    if (ui_button(ui, b_options, "Options", true)) {
        app_play(app, CUE_CLICK);
        app->screen = SCREEN_OPTIONS;
        return;
    }
    ui_tooltip(ui, b_options, "Options", "Music and sound volume, fullscreen.", COL_TEXT);

    if (ui_button(ui, b_quit, "Quit", true) || input_pressed(app->input, ACTION_BACK)) {
        app->quit_requested = true;
        return;
    }

    static const char *const K[] = { "Arrows", "Space", "Esc" };
    static const char *const L[] = { "Move", "Select", "Quit" };
    screens_draw_legend(app, 6, RENDER_INTERNAL_H - 12, K, L, 3);
    ui_text_right(ui, RENDER_INTERNAL_W - 3, RENDER_INTERNAL_H - 12, "v0.1", COL_TEXT_DIM);
}
