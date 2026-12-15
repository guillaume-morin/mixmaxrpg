/* ============================================================================
 * app/screen_results.c -- end-of-run summary over the frozen battle scene.
 * ========================================================================== */

#include "app/screens.h"

#include "sim/num.h"

#include <stdio.h>

static void row(Ui *ui, Rect win, int line, const char *label, const char *value, Color vc) {
    const int y = win.y + 22 + line * FONT_LINE_H;
    ui_text(ui, win.x + 12, y, label, COL_TEXT_DIM);
    ui_text_right(ui, win.x + win.w - 12, y, value, vc);
}

void screen_results_frame(App *app) {
    Ui        *ui  = &app->ui;
    const Run *run = &app->sim.run;
    char buf[48];

    /* Frozen scene behind, dimmed. */
    combat_view_draw(&app->view, &app->sim, &app->art, &app->font, &app->fx, ui->r);
    ui_fill(ui, rect_make(0, 0, RENDER_INTERNAL_W, RENDER_INTERNAL_H), C_RGBA(10, 8, 24, 170));

    const Rect win = rect_make(70, 20, 180, 140);
    ui_panel(ui, win, PANEL_WINDOW);
    const bool wiped = run->end == RUN_END_WIPE;
    ui_text_centered(ui, rect_make(win.x, win.y + 6, win.w, 10),
                     wiped ? "Party wiped out" : "Retreated safely",
                     wiped ? COL_DMG_TAKEN : COL_TEXT);

    int line = 0;
    snprintf(buf, sizeof(buf), "%d", run->floor);
    row(ui, win, line++, "Floor reached", buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "%d", app->sim.guild.best_floor);
    row(ui, win, line++, "Best floor", buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "%d", run->kills);
    row(ui, win, line++, "Foes defeated", buf, COL_TEXT);
    num_format(buf, sizeof(buf), run->gold_earned);
    row(ui, win, line++, "Gold earned", buf, COL_GOLD);
    num_format(buf, sizeof(buf), run->xp_earned);
    row(ui, win, line++, "XP per member", buf, COL_XP);
    snprintf(buf, sizeof(buf), "%d", run->levels_gained);
    row(ui, win, line++, "Levels gained", buf, COL_TEXT);
    snprintf(buf, sizeof(buf), "%d", run->relics_found);
    row(ui, win, line++, "Relics found", buf, run->relics_found ? COL_GOLD : COL_TEXT);
    const int secs = (int)run->elapsed;
    snprintf(buf, sizeof(buf), "%d:%02d", secs / 60, secs % 60);
    row(ui, win, line++, "Time", buf, COL_TEXT);

    int points = 0;
    for (int c = 0; c < CLASS_COUNT; c++) points += app->sim.guild.members[c].skill_points;
    if (points > 0) {
        snprintf(buf, sizeof(buf), "%d skill points to spend!", points);
        ui_text_centered(ui, rect_make(win.x, win.y + win.h - 34, win.w, 10), buf, COL_GOLD);
    }

    const Rect btn = rect_make(win.x + 20, win.y + win.h - 22, win.w - 40, 16);
    ui_prefer_focus(ui, btn);
    if (ui_button(ui, btn, "Back to guild", true)) {
        sim_leave_run(&app->sim);
        app_go(app, SCREEN_GUILD);
        app_play(app, CUE_CLICK);
        return;
    }
    if (input_pressed(app->input, ACTION_BACK)) {
        sim_leave_run(&app->sim);
        app_close_slot(app);
    }
}
