/* ============================================================================
 * app/screen_slots.c -- choose, start or delete one of the 3 save slots.
 *
 *   +--------------------------------------------------------------+
 *   |                     Choose a save slot                       |
 *   |  +----------------+  +----------------+  +----------------+  |
 *   |  | Slot 1    last |  | Slot 2         |  | Slot 3         |  |
 *   |  | (party)        |  |                |  |                |  |
 *   |  | Best floor  9  |  |     Empty      |  |   Unreadable   |  |
 *   |  | Gold     4.3K  |  |    New game    |  |                |  |
 *   |  | ...            |  |                |  |                |  |
 *   |  |   [Delete]     |  |                |  |   [Delete]     |  |
 *   |  +----------------+  +----------------+  +----------------+  |
 *   |   [Arrows] Move   [Space] Play   [Esc] Back                    |
 *   +--------------------------------------------------------------+
 *
 * Arrows move between the cards and their Delete buttons; Space plays the
 * focused slot. Deleting always takes two presses: Delete, then "Sure?".
 * ========================================================================== */

#include "app/screens.h"

#include "sim/num.h"

#include <stdio.h>

#define CARD_W 96
#define CARD_H 120
#define CARD_Y 26
#define ARM_SECONDS 3.0f

static void format_play_time(char *out, size_t size, double seconds) {
    const int mins = (int)(seconds / 60.0);
    if (mins < 60) snprintf(out, size, "%dm", mins);
    else snprintf(out, size, "%dh %02dm", mins / 60, mins % 60);
}

static void format_date(char *out, size_t size, int64_t unix_seconds) {
    static const char *const MONTHS[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                            "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    SDL_DateTime dt;
    if (unix_seconds <= 0 ||
        !SDL_TimeToDateTime((SDL_Time)unix_seconds * SDL_NS_PER_SECOND, &dt, true) ||
        dt.month < 1 || dt.month > 12) {
        snprintf(out, size, "-");
        return;
    }
    snprintf(out, size, "%d %s %02d:%02d", dt.day, MONTHS[dt.month - 1], dt.hour, dt.minute);
}

static void row(Ui *ui, Rect card, int y, const char *label, const char *value, Color vc) {
    ui_text(ui, card.x + 6, y, label, COL_TEXT_DIM);
    ui_text_right(ui, card.x + card.w - 6, y, value, vc);
}

static void arm_or_delete(App *app, int slot) {
    if (app->delete_armed == slot) {
        slots_delete(&app->slots, slot);
        if (app->settings.last_slot == slot) {
            app->settings.last_slot = -1;
            settings_save(&app->settings, app->slots.dir);
        }
        app->delete_armed = -1;
        char msg[32];
        snprintf(msg, sizeof(msg), "Slot %d deleted", slot + 1);
        app_toast(app, msg);
        app_play(app, CUE_ALLY_DIED);
    } else {
        app->delete_armed = slot;
        app->delete_timer = ARM_SECONDS;
        app_play(app, CUE_CLICK);
    }
}

static void draw_filled_slot(App *app, Rect card, const Guild *g) {
    Ui  *ui = &app->ui;
    char buf[32];

    /* Recruited members, as a quick visual summary. */
    for (int c = 0; c < CLASS_COUNT; c++) {
        const bool on = g->members[c].unlocked;
        art_draw_ex(&app->art, ui->r, art_class_sprite((ClassId)c), card.x + 8 + c * 21, card.y + 16,
                    1, false, on ? COL_WHITE : C_RGB(40, 40, 70));
    }

    int y = card.y + 37;
    snprintf(buf, sizeof(buf), "%d", g->best_floor);
    row(ui, card, y, "Floor", buf, COL_TEXT);
    y += FONT_LINE_H;
    num_format(buf, sizeof(buf), g->gold);
    row(ui, card, y, "Gold", buf, COL_GOLD);
    y += FONT_LINE_H;
    snprintf(buf, sizeof(buf), "%d", g->runs_started);
    row(ui, card, y, "Runs", buf, COL_TEXT);
    y += FONT_LINE_H;
    snprintf(buf, sizeof(buf), "%d/%d", guild_relic_count(g), def_relic_count());
    row(ui, card, y, "Relics", buf, COL_TEXT);
    y += FONT_LINE_H;
    format_play_time(buf, sizeof(buf), g->play_seconds);
    row(ui, card, y, "Played", buf, COL_TEXT);
    y += FONT_LINE_H + 2;
    format_date(buf, sizeof(buf), g->saved_at);
    ui_text_centered(ui, rect_make(card.x, y, card.w, 9), buf, COL_TEXT_DIM);
}

/** Returns true if the slot was opened (screen changed). */
static bool draw_card(App *app, int slot) {
    Ui             *ui   = &app->ui;
    const SlotInfo *info = &app->slots.info[slot];
    const Rect      card = rect_make(10 + slot * (CARD_W + 7), CARD_Y, CARD_W, CARD_H);
    const bool      last = app->settings.last_slot == slot && info->state == SLOT_OK;
    const bool      can_open = info->state != SLOT_CORRUPT;
    char buf[48];

    ui_panel(ui, card, PANEL_WINDOW);
    if (last) ui_frame(ui, rect_inset(card, 1), COL_GOLD);
    if (can_open && (ui_hover(ui, card) || ui_focused(ui, card))) {
        ui_frame(ui, rect_inset(card, 1), COL_WHITE);
    }
    if (last || (slot == 0 && app->settings.last_slot < 0)) ui_prefer_focus(ui, card);

    snprintf(buf, sizeof(buf), "Slot %d", slot + 1);
    ui_text(ui, card.x + 6, card.y + 5, buf, last ? COL_GOLD : COL_TEXT);
    if (last) ui_text_right(ui, card.x + card.w - 6, card.y + 5, "last", COL_GOLD_DARK);

    switch (info->state) {
    case SLOT_OK:
        draw_filled_slot(app, card, &info->guild);
        break;
    case SLOT_EMPTY:
        ui_text_centered(ui, rect_make(card.x, card.y + 44, card.w, 10), "Empty", COL_TEXT_DIM);
        ui_text_centered(ui, rect_make(card.x, card.y + 58, card.w, 10), "New game", COL_TEXT);
        break;
    case SLOT_CORRUPT:
        ui_text_centered(ui, rect_make(card.x, card.y + 44, card.w, 10), "Unreadable", COL_DMG_TAKEN);
        ui_text_wrapped(ui, card.x + 8, card.y + 58, card.w - 16, "Delete it to reuse this slot.",
                        COL_TEXT_DIM);
        break;
    }

    /* Delete button first, so its click is not also taken as "open". */
    if (info->state != SLOT_EMPTY) {
        const bool armed = app->delete_armed == slot;
        const Rect del   = rect_make(card.x + 18, card.y + card.h - 19, card.w - 36, 13);
        if (ui_button(ui, del, armed ? "Sure?" : "Delete", true)) arm_or_delete(app, slot);
        ui_tooltip(ui, del, "Delete this save", "Press it twice. This cannot be undone.",
                   COL_DMG_TAKEN);
    }

    if (can_open && ui_clicked(ui, card)) {
        app_play(app, CUE_CLICK);
        return app_open_slot(app, slot);
    }
    return false;
}

static void draw_footer(App *app) {
    const int y = CARD_Y + CARD_H + 10;
    if (app->delete_armed >= 0) {
        char msg[64];
        snprintf(msg, sizeof(msg), "Press Sure? to delete Slot %d", app->delete_armed + 1);
        ui_text_centered(&app->ui, rect_make(0, y, RENDER_INTERNAL_W, 10), msg, COL_DMG_TAKEN);
        return;
    }
    static const char *const K[] = { "Arrows", "Space", "Esc" };
    static const char *const L[] = { "Move", "Play", "Back" };
    screens_draw_legend(app, 64, y, K, L, 3);
}

void screen_slots_frame(App *app) {
    screens_draw_backdrop(app, 150);
    ui_text_centered(&app->ui, rect_make(0, 10, RENDER_INTERNAL_W, 10), "Play - choose a save slot",
                     COL_GOLD);

    for (int s = 0; s < SLOT_COUNT; s++) {
        if (draw_card(app, s)) return;
    }
    draw_footer(app);

    if (input_pressed(app->input, ACTION_BACK)) {
        if (app->delete_armed >= 0) app->delete_armed = -1; /* cancel a pending delete */
        else app->screen = SCREEN_MENU;
    }
}
