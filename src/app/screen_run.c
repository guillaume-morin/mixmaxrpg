/* ============================================================================
 * app/screen_run.c -- the run: live combat scene, party cards, boon draft.
 *
 *   +--------------------------------------------------------------+
 *   | Floor 3 - Wave 2/4   Boons 2                          (g) 4.3K |
 *   | [Damage /s]                              [x2] [Retreat]      |
 *   | Mage  1.2K  (meter, optional)                                |
 *   |        party  >>>                 <<<  foes                  |  scene
 *   |                                                              |
 *   +--------------+--------------+--------------+-----------------+
 *   | Warrior Lv14 | Priest  Lv12 | Mage    Lv10 | Rogue    Lv 8   |  cards
 *   | HP [=====  ] | HP [=======] | ...          | ...             |
 *   +--------------+--------------+--------------+-----------------+
 *
 * Combat itself takes no input (fully auto, openspec/specs/combat). The player's
 * decisions during a run: boon picks, speed, and when to retreat. Arrows +
 * Space reach everything; Esc twice leaves to the title.
 * ========================================================================== */

#include "app/screens.h"

#include "sim/balance.h"
#include "sim/num.h"

#include <stdio.h>
#include <string.h>

#define CARD_Y 110
#define CARD_W 78
#define CARD_H 68

/* --- Top bar --------------------------------------------------------------- */

static void draw_run_top_bar(App *app) {
    Ui        *ui  = &app->ui;
    const Run *run = &app->sim.run;
    char buf[64];

    ui_fill(ui, rect_make(0, 0, RENDER_INTERNAL_W, 12), C_RGB(28, 22, 52));
    ui_fill(ui, rect_make(0, 11, RENDER_INTERNAL_W, 1), COL_OUTLINE);

    if (run->phase == RUN_BOON_PICK) snprintf(buf, sizeof(buf), "Floor %d cleared", run->floor - 1);
    else if (run_is_boss_wave(run)) snprintf(buf, sizeof(buf), "Floor %d - BOSS", run->floor);
    else snprintf(buf, sizeof(buf), "Floor %d - Wave %d/%d", run->floor, run->wave, BAL_WAVES_PER_FLOOR);
    const bool boss = run_is_boss_wave(run) && run->phase != RUN_BOON_PICK;
    ui_text(ui, 4, 2, buf, boss ? COL_DMG_TAKEN : COL_TEXT);

    /* Boons owned this run, listed in the tooltip. */
    snprintf(buf, sizeof(buf), "Boons %d", run->boon_count);
    const Rect boons = rect_make(124, 0, 54, 12);
    ui_text(ui, boons.x, 2, buf, COL_GOLD);
    char list[256] = "";
    for (int i = 0; i < run->boon_count; i++) {
        const BoonDef *bd = def_boon(run->boons[i]);
        strncat(list, bd->name, sizeof(list) - strlen(list) - 1);
        if (i + 1 < run->boon_count) strncat(list, ", ", sizeof(list) - strlen(list) - 1);
    }
    ui_tooltip(ui, boons, "Boons this run",
               run->boon_count ? list : "None yet. Clear a floor to draft one.", COL_GOLD);

    num_format(buf, sizeof(buf), app->sim.guild.gold);
    const int gx = RENDER_INTERNAL_W - 4 - font_text_width(buf);
    ui_icon(ui, ICON_GOLD, gx - 10, 2);
    ui_text(ui, gx, 2, buf, COL_GOLD);
}

/* Speed and Retreat sit in the top-right corner of the scene. */
static void draw_run_controls(App *app) {
    Ui        *ui  = &app->ui;
    const Run *run = &app->sim.run;
    char buf[16];

    const Rect retreat = rect_make(RENDER_INTERNAL_W - 52, 14, 50, 12);
    const Rect speed   = rect_make(retreat.x - 34, 14, 32, 12);
    ui_prefer_focus(ui, speed);

    snprintf(buf, sizeof(buf), "x%d", app_speed_multiplier(app));
    if (ui_button(ui, speed, buf, true)) {
        app_cycle_speed(app);
        app_play(app, CUE_CLICK);
    }
    ui_tooltip(ui, speed, "Game speed", "Cycles x1, x2 and x4.", COL_TEXT);

    const bool can_retreat = run->phase != RUN_OVER;
    const bool armed       = app->retreat_confirm > 0;
    if (ui_button(ui, retreat, armed ? "Sure?" : "Retreat", can_retreat)) {
        if (armed) {
            sim_retreat(&app->sim);
            app->retreat_confirm = 0;
        } else {
            app->retreat_confirm = 2.0f;
            app_toast(app, "Press Sure? to end the run");
        }
    }
    ui_tooltip(ui, retreat, "Retreat",
               "End the run now. You keep gold, XP and relics; boons are lost.", COL_TEXT);
}

/* Damage meter in the top-left corner of the scene, when turned on in Options. */
static void draw_meter(App *app) {
    if (!app->settings.damage_meter) return;
    if (damage_meter_draw(&app->meter, &app->ui, &app->sim.run, 2, 14, &app->settings.meter_mode)) {
        app_play(app, CUE_CLICK);
        settings_save(&app->settings, app->slots.dir); /* remember the chosen mode */
    }
}

/* --- Party cards ----------------------------------------------------------- */

static void draw_card(App *app, int c, Rect r) {
    Ui             *ui = &app->ui;
    const Ally     *a  = &app->sim.run.allies[c];
    const ClassDef *cd = def_class((ClassId)c);
    const Member   *m  = &app->sim.guild.members[c];
    char buf[48];

    ui_panel(ui, r, PANEL_WINDOW);
    if (!a->present) {
        ui_icon(ui, ICON_LOCK, r.x + 6, r.y + 8);
        ui_text(ui, r.x + 18, r.y + 8, cd->name, COL_TEXT_DIM);
        snprintf(buf, sizeof(buf), "Floor %d", cd->unlock_best_floor);
        ui_text(ui, r.x + 18, r.y + 20, buf, COL_TEXT_DIM);
        ui_focusable(ui, r);
        ui_tooltip(ui, r, cd->name, "Joins when the party reaches this floor.", COL_TEXT_DIM);
        return;
    }

    const Color tint = a->alive ? COL_WHITE : C_RGB(90, 80, 110);
    art_draw_ex(&app->art, ui->r, art_class_sprite((ClassId)c), r.x + 4, r.y + 4, 1, false, tint);
    ui_text(ui, r.x + 22, r.y + 4, cd->name, a->alive ? palette_class_text((ClassId)c) : COL_TEXT_DIM);
    snprintf(buf, sizeof(buf), "Lv %d", m->level);
    ui_text(ui, r.x + 22, r.y + 13, buf, COL_TEXT_DIM);
    if (a->bless_timer > 0) ui_icon(ui, ICON_BLESSING, r.x + r.w - 12, r.y + 4);

    /* HP + shield */
    const Rect hp = rect_make(r.x + 4, r.y + 25, r.w - 8, 7);
    const double frac = a->hp / a->stats.max_hp;
    ui_bar(ui, hp, (float)frac, frac < 0.3 ? COL_HP_LOW : COL_HP, COL_BAR_BACK);
    if (a->shield > 0) {
        ui_bar(ui, rect_make(hp.x, hp.y - 3, hp.w, 3), (float)(a->shield / a->stats.max_hp),
               COL_SHIELD, COL_BAR_BACK);
    }
    char cur[16], max[16];
    num_format(cur, sizeof(cur), a->hp);
    num_format(max, sizeof(max), a->stats.max_hp);
    snprintf(buf, sizeof(buf), a->alive ? "%s/%s" : "Fallen", cur, max);
    ui_text(ui, r.x + 5, r.y + 35, buf, a->alive ? COL_TEXT : COL_DMG_TAKEN);

    /* XP toward next level (guild-wide progress, live) */
    const Rect xp = rect_make(r.x + 4, r.y + 46, r.w - 8, 4);
    ui_bar(ui, xp, (float)(m->xp / guild_xp_to_next(m->level)), COL_XP, COL_BAR_BACK);

    char dmg[16];
    num_format(dmg, sizeof(dmg), cd->role == ROLE_HEALER ? a->stats.heal : a->stats.damage);
    snprintf(buf, sizeof(buf), "%s %s", cd->role == ROLE_HEALER ? "Heal" : "Dmg", dmg);
    ui_text(ui, r.x + 5, r.y + 54, buf, COL_TEXT_DIM);

    char tip[200];
    snprintf(tip, sizeof(tip), "%s Acts every %.2fs. Crit %.0f%%.", cd->blurb, a->stats.interval,
             a->stats.crit_chance * 100.0f);
    ui_focusable(ui, r); /* the keyboard can visit cards to read their tooltip */
    ui_tooltip(ui, r, cd->name, tip, palette_class_color((ClassId)c));
}

static void draw_party_cards(App *app) {
    for (int c = 0; c < CLASS_COUNT; c++) {
        draw_card(app, c, rect_make(2 + c * (CARD_W + 2), CARD_Y, CARD_W, CARD_H));
    }
}

/* --- Boon draft modal ------------------------------------------------------ */

static void draw_boon_modal(App *app) {
    Ui        *ui  = &app->ui;
    const Run *run = &app->sim.run;
    const Rect win = rect_make(14, 22, 292, 132);
    ui_set_modal(ui, win);

    ui_fill(ui, rect_make(0, 12, RENDER_INTERNAL_W, RENDER_INTERNAL_H - 12), C_RGBA(10, 8, 24, 150));
    ui_panel(ui, win, PANEL_WINDOW);

    char buf[64];
    snprintf(buf, sizeof(buf), "Floor %d cleared!  Choose a boon", run->floor - 1);
    ui_text_centered(ui, rect_make(win.x, win.y + 4, win.w, 10), buf, COL_GOLD);

    int chosen = -1;

    for (int i = 0; i < BAL_BOON_CHOICES; i++) {
        const BoonDef *bd   = def_boon(run->offer[i]);
        const Rect     card = rect_make(win.x + 8 + i * 94, win.y + 18, 88, 94);
        const bool     hot  = ui_hover(ui, card) || ui_focused(ui, card);
        const Color    name = bd->rarity == RARITY_RARE ? COL_GOLD : COL_TEXT;

        ui_panel(ui, card, PANEL_CARD);
        if (hot) ui_frame(ui, rect_inset(card, 1), COL_WHITE);
        if (bd->rarity == RARITY_RARE) ui_frame(ui, card, COL_GOLD);

        art_draw_ex(&app->art, ui->r, art_tag_icon(bd->tag), card.x + card.w / 2 - 8, card.y + 6, 2,
                    false, COL_WHITE);
        ui_text_centered(ui, rect_make(card.x, card.y + 25, card.w, 10), bd->name, name);
        ui_text_centered(ui, rect_make(card.x, card.y + 34, card.w, 10),
                         bd->rarity == RARITY_RARE ? "Rare" : def_tag_name(bd->tag),
                         bd->rarity == RARITY_RARE ? COL_GOLD_DARK : COL_TEXT_DIM);
        ui_fill(ui, rect_make(card.x + 6, card.y + 45, card.w - 12, 1), COL_WIN_SHADE);
        ui_text_wrapped(ui, card.x + 5, card.y + 49, card.w - 10, bd->desc, COL_TEXT);
        if (i == 0) ui_prefer_focus(ui, card);
        if (ui_clicked(ui, card)) chosen = i;
    }

    static const char *const K[] = { "Arrows", "Space" };
    static const char *const L[] = { "Move", "Choose" };
    screens_draw_legend(app, win.x + 72, win.y + win.h - 15, K, L, 2);

    if (chosen >= 0 && sim_pick_boon(&app->sim, chosen)) app_play(app, CUE_FLOOR);
}

/* Esc during a run: first press warns, second ends the run and leaves. */
static void handle_back(App *app) {
    if (!input_pressed(app->input, ACTION_BACK)) return;
    if (app->back_confirm > 0) {
        sim_retreat(&app->sim);
        sim_leave_run(&app->sim);
        app->back_confirm = 0;
        app_close_slot(app);
    } else {
        app->back_confirm = 2.0f;
        app_toast(app, "Esc again: end run, go to menu");
    }
}

void screen_run_frame(App *app) {
    combat_view_draw(&app->view, &app->sim, &app->art, &app->font, &app->fx, app->ui.r);
    draw_party_cards(app);
    draw_run_top_bar(app);
    if (app->sim.run.phase == RUN_BOON_PICK) {
        draw_boon_modal(app);
    } else {
        draw_run_controls(app);
        draw_meter(app);
    }
    handle_back(app);
}
