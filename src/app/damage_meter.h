#ifndef MMR_APP_DAMAGE_METER_H
#define MMR_APP_DAMAGE_METER_H

/* ============================================================================
 * app/damage_meter.h -- per-member meter shown in the corner of the battle
 * scene, like the damage meters of MMO raids (openspec/specs/screens,
 * "Damage meter").
 *
 *   +- Damage /s -----+     one row per member in the run, sorted by value,
 *   | Mage       1.2K |     each a bar in the class colour sized against the
 *   | Rogue       870 |     top row. The header is a button: Space or a click
 *   | Warrior     410 |     cycles Damage -> Healing -> Absorbs.
 *   | Priest       95 |
 *   +-----------------+
 *
 * Values are totals for the current run divided by the run's combat time
 * (Run.elapsed). Fed from sim events only, so it is purely cosmetic: it
 * keeps counting while hidden, and resetting it never changes the game.
 * ========================================================================== */

#include "sim/events.h"
#include "sim/run.h"
#include "ui/ui.h"

typedef enum {
    METER_DAMAGE,  /**< damage dealt, damage over time credited to whoever applied it */
    METER_HEALING, /**< effective healing (overheal is not counted) */
    METER_ABSORB,  /**< damage soaked by shields, credited to whoever gave the shield */
    METER_MODE_COUNT
} MeterMode;

typedef struct {
    Num total[METER_MODE_COUNT][CLASS_COUNT];
} DamageMeter;

void damage_meter_reset(DamageMeter *m);
void damage_meter_on_event(DamageMeter *m, const SimEvent *ev);
/** Per-second value of one member for one mode. */
Num damage_meter_rate(const DamageMeter *m, const Run *run, MeterMode mode, int member);
/** Draw the meter with its top-left at (x, y). Cycles *mode when the header is pressed;
 *  returns true when it did. */
bool damage_meter_draw(const DamageMeter *m, Ui *ui, const Run *run, int x, int y, int *mode);

#endif
