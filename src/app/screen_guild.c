/* ============================================================================
 * app/screen_guild.c -- between runs: pick a member, spend skill points
 * and gold, start the next run.
 *
 *   +--------------------------------------------------------------+
 *   | Guild                                              (g) 4.32K |
 *   +----------+---------------------------------------------------+
 *   | Warrior  |  Mage - Damage                  Lv 10  (*) 3 pts  |
 *   | Priest   |  XP [=======-----]          HP 72  DMG 16  0.6/s  |
 *   | Mage  <  |   Fire        Frost       Arcane                   |
 *   | Rogue    |  [Kindle ]  [Frostbite]  [Focus ]                 |
 *   |          |  [Inferno]  [Shatter  ]  [Haste ]                 |
 *   +----------+  Weapon Lv6 [Buy 103g]        Armor Lv5 [Buy 60g]   |
 *   | Relics   +---------------------------------------------------+
 *   |          |  [Esc] Menu                         [Start run]  |
 *   +----------+---------------------------------------------------+
 * ========================================================================== */

#include "app/screens.h"

#include "sim/balance.h"
#include "sim/num.h"
#include "sim/stats.h"

#include <stdio.h>
#include <string.h>

#define LEFT_X   4
#define LEFT_W   84
#define TAB_Y    16
#define TAB_H    26
#define MAIN_X   92
#define MAIN_Y   16
#define MAIN_W   224
#define MAIN_H   140
#define COL_W    72
#define COL_STEP 73

static const char *role_name(Role r) {
    switch (r) {
    case ROLE_TANK:   return "Tank";
    case ROLE_HEALER: return "Healer";
    case ROLE_DAMAGE: return "Damage";
    }
    return "";
}

/* --- Left column ----------------------------------------------------------- */

static void draw_member_tabs(App *app) {
    Ui          *ui = &app->ui;
    const Guild *g  = &app->sim.guild;

    for (int c = 0; c < CLASS_COUNT; c++) {
        const Member   *m  = &g->members[c];
        const ClassDef *cd = def_class((ClassId)c);
        const Rect      r  = rect_make(LEFT_X, TAB_Y + c * (TAB_H + 2), LEFT_W, TAB_H);
        const bool      sel = (int)app->selected == c;

        ui_panel(ui, r, sel ? PANEL_WINDOW : PANEL_CARD);
        if (sel) ui_frame(ui, rect_inset(r, 1), COL_GOLD);
        if ((ui_hover(ui, r) || ui_focused(ui, r)) && !sel) ui_frame(ui, rect_inset(r, 1), COL_WIN_BORDER);

        if (!m->unlocked) {
            art_draw_ex(&app->art, ui->r, art_class_sprite((ClassId)c), r.x + 4, r.y + 5, 1, false,
                        C_RGB(40, 40, 70));
            ui_icon(ui, ICON_LOCK, r.x + 8, r.y + 9);
            ui_text(ui, r.x + 24, r.y + 4, cd->name, COL_TEXT_DIM);
            char buf[24];
            snprintf(buf, sizeof(buf), "Floor %d", cd->unlock_best_floor);
            ui_text(ui, r.x + 24, r.y + 14, buf, COL_TEXT_DIM);
            ui_tooltip(ui, r, cd->name, "Joins the guild when your party first reaches this floor.",
                       palette_class_color((ClassId)c));
        } else {
            art_draw(&app->art, ui->r, art_class_sprite((ClassId)c), r.x + 4, r.y + 5, false);
            ui_text(ui, r.x + 24, r.y + 4, cd->name, palette_class_text((ClassId)c));
            char buf[24];
            snprintf(buf, sizeof(buf), "Lv %d", m->level);
            ui_text(ui, r.x + 24, r.y + 14, buf, COL_TEXT);
            if (m->skill_points > 0) ui_icon(ui, ICON_POINT, r.x + r.w - 12, r.y + 4);
        }
        if (ui_clicked(ui, r)) {
            app->selected = (ClassId)c;
            app_play(app, CUE_CLICK);
        }
    }
}

static void draw_relics(App *app) {
    Ui          *ui = &app->ui;
    const Guild *g  = &app->sim.guild;
    const Rect   r  = rect_make(LEFT_X, 140, LEFT_W, 36);
    ui_panel(ui, r, PANEL_WINDOW);

    char buf[32];
    snprintf(buf, sizeof(buf), "Relics %d/%d", guild_relic_count(g), def_relic_count());
    ui_text(ui, r.x + 4, r.y + 4, buf, COL_GOLD);
    ui_tooltip(ui, rect_make(r.x, r.y, r.w, 12), "Relics",
               "Rare boss drops. Permanent, they boost the whole party.", COL_GOLD);

    for (int i = 0; i < def_relic_count() && i < 8; i++) {
        const RelicDef *rd   = def_relic(i);
        const Rect      cell = rect_make(r.x + 3 + i * 10, r.y + 17, 9, 9);
        ui_focusable(ui, cell); /* so the keyboard can read relic tooltips */
        if (guild_has_relic(g, i)) {
            ui_icon(ui, art_tag_icon(rd->tag), cell.x, cell.y);
            ui_tooltip(ui, cell, rd->name, rd->desc, COL_GOLD);
        } else {
            ui_fill(ui, rect_make(cell.x + 2, cell.y + 2, 4, 4), C_RGB(20, 18, 48));
            ui_tooltip(ui, cell, "???", "Not found yet. Bosses may drop it.", COL_TEXT_DIM);
        }
    }
}

/* --- Main panel ------------------------------------------------------------ */

static void draw_header(App *app, Rect p, const MemberStats *st) {
    Ui             *ui = &app->ui;
    const ClassId   c  = app->selected;
    const ClassDef *cd = def_class(c);
    const Member   *m  = &app->sim.guild.members[c];
    char buf[64];

    snprintf(buf, sizeof(buf), "%s - %s", cd->name, role_name(cd->role));
    ui_text(ui, p.x + 6, p.y + 5, buf, palette_class_text(c));
    ui_tooltip(ui, rect_make(p.x + 4, p.y + 3, 110, 10), cd->name, cd->blurb,
               palette_class_color(c));

    snprintf(buf, sizeof(buf), "Lv %d", m->level);
    ui_text_right(ui, p.x + p.w - 52, p.y + 5, buf, COL_TEXT);
    ui_icon(ui, ICON_POINT, p.x + p.w - 46, p.y + 4);
    snprintf(buf, sizeof(buf), "%d pts", m->skill_points);
    ui_text(ui, p.x + p.w - 36, p.y + 5, buf, m->skill_points > 0 ? COL_GOLD : COL_TEXT_DIM);
    ui_tooltip(ui, rect_make(p.x + p.w - 48, p.y + 3, 46, 10), "Skill points",
               "One per level. Click a skill below to rank it up.", COL_GOLD);

    /* XP bar */
    const Num  need = guild_xp_to_next(m->level);
    const Rect bar  = rect_make(p.x + 6, p.y + 16, 96, 6);
    ui_bar(ui, bar, (float)(m->xp / need), COL_XP, COL_BAR_BACK);
    char a[16], b[16];
    num_format(a, sizeof(a), m->xp);
    num_format(b, sizeof(b), need);
    snprintf(buf, sizeof(buf), "%s/%s XP", a, b);
    ui_text(ui, bar.x + bar.w + 4, p.y + 15, buf, COL_TEXT_DIM);
    ui_tooltip(ui, rect_make(bar.x, bar.y - 2, 160, 10), "Experience",
               "Earned by every member present when a foe dies. Levels give stats and a skill point.",
               COL_XP);

    /* Stats (no boons: what the member brings into a fresh run) */
    char hp[16], dmg[16];
    num_format(hp, sizeof(hp), st->max_hp);
    num_format(dmg, sizeof(dmg), cd->role == ROLE_HEALER ? st->heal : st->damage);
    snprintf(buf, sizeof(buf), "HP %s %s %s %.1f/s", hp, cd->role == ROLE_HEALER ? "HEAL" : "DMG",
             dmg, 1.0 / st->interval);
    ui_text(ui, p.x + 6, p.y + 27, buf, COL_TEXT);

    const Rect reset = rect_make(p.x + p.w - 64, p.y + 26, 58, 11);
    if (ui_button(ui, reset, "Reset", true)) {
        sim_reset_skills(&app->sim, c);
        app_mark_dirty(app);
        app_play(app, CUE_CLICK);
    }
    ui_tooltip(ui, reset, "Reset skills",
               "Refund every skill point of this member. Free in the prototype.", COL_TEXT);
}

static void try_rank_skill(App *app, int skill) {
    const char *why = NULL;
    if (!guild_can_rank_skill(&app->sim.guild, app->selected, skill, &why)) {
        if (why) app_toast(app, why);
        return;
    }
    if (sim_rank_skill(&app->sim, app->selected, skill)) {
        app_mark_dirty(app);
        app_play(app, CUE_LEVEL_UP);
    }
}

static void draw_skill_node(App *app, Rect r, int skill) {
    Ui                 *ui   = &app->ui;
    const ClassId       c    = app->selected;
    const SkillDef     *sd   = &def_skill_tree(c)->skills[skill];
    const Member       *m    = &app->sim.guild.members[c];
    const int           rank = m->skill_rank[skill];
    const char         *why  = NULL;
    const bool          can  = guild_can_rank_skill(&app->sim.guild, c, skill, &why);
    const bool          tier_locked = (skill % SKILL_TIERS) > 0 &&
                                      m->skill_rank[skill - 1] < BAL_SKILL_TIER2_REQ;
    const bool          maxed = rank >= BAL_SKILL_MAX_RANK;

    ui_panel(ui, r, PANEL_CARD);
    if (maxed) ui_frame(ui, rect_inset(r, 1), COL_GOLD);
    else if (can && (ui_hover(ui, r) || ui_focused(ui, r))) ui_frame(ui, rect_inset(r, 1), COL_WHITE);

    const Color name_col = tier_locked ? COL_TEXT_DIM : COL_TEXT;
    if (tier_locked) ui_icon(ui, ICON_LOCK, r.x + 3, r.y + 3);
    else ui_icon(ui, art_tag_icon(sd->tag), r.x + 3, r.y + 3);
    ui_text(ui, r.x + 12, r.y + 3, sd->name, name_col);

    /* Rank pips */
    for (int i = 0; i < BAL_SKILL_MAX_RANK; i++) {
        const Rect pip = rect_make(r.x + 4 + i * 6, r.y + 15, 5, 4);
        ui_fill(ui, pip, COL_OUTLINE);
        ui_fill(ui, rect_inset(pip, 1), i < rank ? palette_tag_color(sd->tag) : C_RGB(20, 18, 48));
    }
    if (can) ui_text_right(ui, r.x + r.w - 4, r.y + 13, "+1", COL_GOLD);

    char body[200];
    snprintf(body, sizeof(body), "%s Rank %d/%d.%s%s", sd->desc, rank, BAL_SKILL_MAX_RANK,
             why ? " " : "", why ? why : " Select it to rank up.");
    ui_tooltip(ui, r, sd->name, body, palette_tag_color(sd->tag));

    if (ui_clicked(ui, r)) try_rank_skill(app, skill);
}

static void draw_skill_tree(App *app, Rect p) {
    Ui                 *ui   = &app->ui;
    const SkillTreeDef *tree = def_skill_tree(app->selected);
    const int           top  = p.y + 40;

    for (int b = 0; b < SKILL_BRANCHES; b++) {
        const int x = p.x + 4 + b * COL_STEP;
        const Rect head = rect_make(x, top, COL_W, 9);
        ui_text_centered(ui, head, tree->branch_names[b], COL_GOLD);

        const Rect n1 = rect_make(x, top + 10, COL_W, 22);
        const Rect n2 = rect_make(x, top + 38, COL_W, 22);
        /* connector */
        ui_fill(ui, rect_make(x + COL_W / 2 - 1, n1.y + n1.h, 3, n2.y - n1.y - n1.h), COL_OUTLINE);
        ui_fill(ui, rect_make(x + COL_W / 2, n1.y + n1.h, 1, n2.y - n1.y - n1.h), COL_WIN_SHADE);
        draw_skill_node(app, n1, b * SKILL_TIERS + 0);
        draw_skill_node(app, n2, b * SKILL_TIERS + 1);
    }
}

static void draw_gear(App *app, Rect p) {
    Ui           *ui = &app->ui;
    const ClassId c  = app->selected;
    const Member *m  = &app->sim.guild.members[c];
    static const char *const NAMES[GEAR_SLOT_COUNT] = { "Weapon", "Armor" };
    static const char *const DESCS[GEAR_SLOT_COUNT] = {
        "x1.12 damage and healing per level.",
        "x1.12 max HP per level.",
    };

    for (int s = 0; s < GEAR_SLOT_COUNT; s++) {
        const int x = p.x + 4 + s * 110;
        const int y = p.y + 104;
        char buf[48], cost[16];
        snprintf(buf, sizeof(buf), "%s Lv %d", NAMES[s], m->gear_level[s]);
        ui_text(ui, x + 2, y, buf, COL_TEXT);

        num_format(cost, sizeof(cost), guild_gear_cost((GearSlot)s, m->gear_level[s]));
        snprintf(buf, sizeof(buf), "Buy %sg", cost);
        const bool can = guild_can_buy_gear(&app->sim.guild, c, (GearSlot)s);
        const Rect btn = rect_make(x, y + 10, 106, 16);
        if (ui_button(ui, btn, buf, can) && sim_buy_gear(&app->sim, c, (GearSlot)s)) {
            app_mark_dirty(app);
            app_play(app, CUE_CLICK);
        }
        char tip[96];
        snprintf(tip, sizeof(tip), "%s%s", DESCS[s], can ? "" : " Not enough gold.");
        ui_tooltip(ui, btn, NAMES[s], tip, COL_TEXT);
    }
}

static void draw_main_panel(App *app) {
    Ui        *ui = &app->ui;
    const Rect p  = rect_make(MAIN_X, MAIN_Y, MAIN_W, MAIN_H);
    ui_panel(ui, p, PANEL_WINDOW);

    MemberStats st;
    stats_compute_member(&app->sim.guild, app->selected, NULL, 0, &st);
    draw_header(app, p, &st);
    draw_skill_tree(app, p);
    draw_gear(app, p);
}

/* --- Bottom bar ------------------------------------------------------------ */

static void draw_bottom(App *app) {
    Ui          *ui = &app->ui;
    const Rect   bar = rect_make(MAIN_X, 160, MAIN_W, 16);

    static const char *const K[] = { "Esc" };
    static const char *const L[] = { "Menu" };
    screens_draw_legend(app, bar.x + 2, bar.y + 4, K, L, 1);

    const Rect start = rect_make(bar.x + bar.w - 96, bar.y, 96, 16);
    ui_prefer_focus(ui, start);
    if (ui_button(ui, start, "Start run", true)) {
        if (sim_start_run(&app->sim)) {
            combat_view_reset(&app->view);
            app->over_timer = 0;
            app_go(app, SCREEN_RUN);
            app_play(app, CUE_FLOOR);
        }
    }
    ui_tooltip(ui, start, "Start run",
               "Fight from floor 1 as deep as you can. Gold, XP and relics are kept; boons are lost.",
               COL_TEXT);
}

void screen_guild_frame(App *app) {
    if (input_pressed(app->input, ACTION_BACK)) {
        app_close_slot(app); /* saves, then back to the title screen */
        return;
    }

    char title[48];
    snprintf(title, sizeof(title), "Slot %d  -  best floor %d", app->slot + 1,
             app->sim.guild.best_floor);
    screens_draw_top_bar(app, title);
    draw_member_tabs(app);
    draw_relics(app);

    if (app->sim.guild.members[app->selected].unlocked) {
        draw_main_panel(app);
    } else {
        const Rect p = rect_make(MAIN_X, MAIN_Y, MAIN_W, MAIN_H);
        ui_panel(&app->ui, p, PANEL_WINDOW);
        const ClassDef *cd = def_class(app->selected);
        char buf[96];
        snprintf(buf, sizeof(buf), "%s joins when your party reaches floor %d.", cd->name,
                 cd->unlock_best_floor);
        ui_text_wrapped(&app->ui, p.x + 10, p.y + 50, p.w - 20, buf, COL_TEXT);
        ui_text_wrapped(&app->ui, p.x + 10, p.y + 72, p.w - 20, cd->blurb, COL_TEXT_DIM);
    }
    draw_bottom(app);
}
