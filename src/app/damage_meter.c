/* app/damage_meter.c -- see damage_meter.h. */

#include "app/damage_meter.h"

#include "gfx/palette.h"
#include "sim/defs.h"
#include "sim/num.h"

#include <stdio.h>
#include <string.h>

#define METER_W     68
#define HEADER_H    11
#define ROW_H       9

static const char *const MODE_TITLE[METER_MODE_COUNT] = { "Damage /s", "Healing /s", "Absorbs /s" };
static const char *const MODE_TIP[METER_MODE_COUNT] = {
    "Damage per second this run. Burn and Bleed count for whoever applied them.",
    "Healing per second this run. Overhealing is not counted.",
    "Damage soaked by shields per second this run, for whoever gave the shield.",
};

void damage_meter_reset(DamageMeter *m) {
    memset(m, 0, sizeof(*m));
}

static void add(DamageMeter *m, MeterMode mode, int member, Num amount) {
    if (member < 0 || member >= CLASS_COUNT || amount <= 0) return;
    m->total[mode][member] += amount;
}

void damage_meter_on_event(DamageMeter *m, const SimEvent *ev) {
    if (ev->actor_side != SIDE_ALLY) return;
    switch (ev->kind) {
    case EV_DAMAGE:
        if (ev->target_side == SIDE_FOE) add(m, METER_DAMAGE, ev->actor, ev->amount);
        break;
    case EV_HEAL:
        add(m, METER_HEALING, ev->actor, ev->amount);
        break;
    case EV_ABSORB:
        add(m, METER_ABSORB, ev->actor, ev->amount);
        break;
    default:
        break;
    }
}

Num damage_meter_rate(const DamageMeter *m, const Run *run, MeterMode mode, int member) {
    const double secs = run->elapsed > 1.0f ? (double)run->elapsed : 1.0;
    return m->total[mode][member] / secs;
}

bool damage_meter_draw(const DamageMeter *m, Ui *ui, const Run *run, int x, int y, int *mode) {
    if (*mode < 0 || *mode >= METER_MODE_COUNT) *mode = METER_DAMAGE;
    const MeterMode mm = (MeterMode)*mode;

    /* Members in this run, highest value first. */
    int order[CLASS_COUNT];
    int n = 0;
    for (int c = 0; c < CLASS_COUNT; c++) {
        if (run->allies[c].present) order[n++] = c;
    }
    for (int i = 1; i < n; i++) {
        for (int j = i; j > 0 && m->total[mm][order[j]] > m->total[mm][order[j - 1]]; j--) {
            const int t = order[j];
            order[j]     = order[j - 1];
            order[j - 1] = t;
        }
    }

    const Rect win = rect_make(x, y, METER_W, HEADER_H + n * ROW_H + 3);
    ui_fill(ui, win, C_RGBA(20, 16, 40, 190));
    ui_frame(ui, win, COL_OUTLINE);

    const Rect header = rect_make(x + 1, y + 1, METER_W - 2, HEADER_H - 1);
    const bool cycled = ui_button(ui, header, MODE_TITLE[mm], true);
    ui_tooltip(ui, header, MODE_TITLE[mm], MODE_TIP[mm], COL_GOLD);
    if (cycled) *mode = (*mode + 1) % METER_MODE_COUNT;

    const Num top = n > 0 ? m->total[mm][order[0]] : 0;
    for (int i = 0; i < n; i++) {
        const int  c   = order[i];
        const int  ry  = y + HEADER_H + 1 + i * ROW_H;
        const Rect row = rect_make(x + 2, ry, METER_W - 4, ROW_H - 1);
        const Num  v   = m->total[mm][c];
        if (top > 0 && v > 0) {
            Color bar = palette_class_color((ClassId)c);
            bar.a     = 150;
            const int w = (int)((double)row.w * (v / top) + 0.5);
            ui_fill(ui, rect_make(row.x, row.y, w < 1 ? 1 : w, row.h), bar);
        }
        ui_text(ui, row.x + 2, row.y, def_class((ClassId)c)->name, COL_TEXT);
        char buf[16];
        num_format(buf, sizeof(buf), damage_meter_rate(m, run, mm, c));
        ui_text_right(ui, row.x + row.w - 1, row.y, buf, v > 0 ? COL_TEXT : COL_TEXT_DIM);
    }
    return cycled;
}
