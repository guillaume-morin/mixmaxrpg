/* ============================================================================
 * app/screen_options.c -- options, reached from the title screen.
 *
 *   +----------------------- Options ------------------------+
 *   |  Music volume     [ - ]  ########--  [ + ]   8         |
 *   |  Sound volume     [ - ]  ######----  [ + ]   6         |
 *   |  Fullscreen       [  Off  ]                            |
 *   |  Screen shake     [  On   ]                            |
 *   |  Damage numbers   [  On   ]                            |
 *   |  Damage meter     [  Off  ]                            |
 *   |  Auto-pick boons  [  Off  ]                            |
 *   |                     [ Back ]                           |
 *   +--------------------------------------------------------+
 *     [Arrows] Move   [Space] Select   [Esc] Back
 *
 * Every control is a button: the arrows move between them, Space presses.
 * Changes apply at once (you hear the new volume) and are saved to
 * settings.txt immediately.
 * ========================================================================== */

#include "app/screens.h"

#include <stdio.h>

#define WIN_X 44
#define WIN_Y 8
#define WIN_W 232
#define WIN_H 154
#define ROW_Y(i) (WIN_Y + 24 + (i) * 16)

static void apply(App *app) {
    app_apply_settings(app, true);
    app_play(app, CUE_CLICK); /* lets the player hear the new sound volume */
}

static int clamp_volume(int v) {
    return v < 0 ? 0 : (v > SETTINGS_VOLUME_MAX ? SETTINGS_VOLUME_MAX : v);
}

/* One volume row: [-] gauge [+] value. Returns the new value. */
static void volume_row(App *app, int row, const char *label, int *value, const char *what) {
    Ui *ui = &app->ui;
    const int y = ROW_Y(row);
    ui_text(ui, WIN_X + 12, y, label, COL_TEXT);

    const Rect minus = rect_make(WIN_X + 110, y - 2, 16, 12);
    const Rect plus  = rect_make(WIN_X + 192, y - 2, 16, 12);
    if (ui_button(ui, minus, "-", *value > 0)) {
        *value = clamp_volume(*value - 1);
        apply(app);
    }
    if (ui_button(ui, plus, "+", *value < SETTINGS_VOLUME_MAX)) {
        *value = clamp_volume(*value + 1);
        apply(app);
    }
    char tip[64];
    snprintf(tip, sizeof(tip), "Lower the %s volume.", what);
    ui_tooltip(ui, minus, label, tip, COL_GOLD);
    snprintf(tip, sizeof(tip), "Raise the %s volume.", what);
    ui_tooltip(ui, plus, label, tip, COL_GOLD);

    for (int i = 0; i < SETTINGS_VOLUME_MAX; i++) {
        const Rect seg = rect_make(WIN_X + 130 + i * 6, y - 1, 5, 9);
        ui_fill(ui, seg, COL_OUTLINE);
        ui_fill(ui, rect_inset(seg, 1), i < *value ? COL_GOLD : C_RGB(20, 18, 48));
    }
    char buf[8];
    snprintf(buf, sizeof(buf), "%d", *value);
    ui_text_right(ui, WIN_X + WIN_W - 10, y, buf, *value ? COL_TEXT : COL_TEXT_DIM);
}

/* One On/Off row. */
static void toggle_row(App *app, int row, const char *label, bool *value, const char *tip) {
    Ui *ui = &app->ui;
    ui_text(ui, WIN_X + 12, ROW_Y(row), label, COL_TEXT);
    const Rect toggle = rect_make(WIN_X + 110, ROW_Y(row) - 2, 48, 12);
    if (ui_button(ui, toggle, *value ? "On" : "Off", true)) {
        *value = !*value;
        apply(app);
    }
    ui_tooltip(ui, toggle, label, tip, COL_GOLD);
}

void screen_options_frame(App *app) {
    Ui *ui = &app->ui;
    screens_draw_backdrop(app, 150);

    const Rect win = rect_make(WIN_X, WIN_Y, WIN_W, WIN_H);
    ui_panel(ui, win, PANEL_WINDOW);
    ui_text_centered(ui, rect_make(win.x, win.y + 6, win.w, 10), "Options", COL_GOLD);

    volume_row(app, 0, "Music volume", &app->settings.music_volume, "music");
    volume_row(app, 1, "Sound volume", &app->settings.sound_volume, "sound effects");

    toggle_row(app, 2, "Fullscreen", &app->settings.fullscreen,
               "Switch between window and fullscreen.");
    toggle_row(app, 3, "Screen shake", &app->settings.screen_shake,
               "Shake the battle scene on critical hits, boss kills and deaths.");
    toggle_row(app, 4, "Damage numbers", &app->settings.damage_numbers,
               "Show floating damage and healing numbers over the fighters.");
    toggle_row(app, 5, "Damage meter", &app->settings.damage_meter,
               "Show damage, healing or absorbs per second for each member during a run.");
    toggle_row(app, 6, "Auto-pick boons", &app->settings.auto_boon,
               "After each boss, take one of the three boons at random instead of choosing.");

    const Rect back = rect_make(win.x + (win.w - 72) / 2, win.y + win.h - 22, 72, 14);
    ui_prefer_focus(ui, back);
    const bool go_back = ui_button(ui, back, "Back", true);

    static const char *const K[] = { "Arrows", "Space", "Esc" };
    static const char *const L[] = { "Move", "Select", "Back" };
    screens_draw_legend(app, 56, win.y + win.h + 8, K, L, 3);

    if (go_back || input_pressed(app->input, ACTION_BACK)) {
        app_play(app, CUE_CLICK);
        app->screen = SCREEN_MENU;
    }
}
