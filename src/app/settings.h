#ifndef MMR_APP_SETTINGS_H
#define MMR_APP_SETTINGS_H

/* ============================================================================
 * app/settings.h -- player options, stored in settings.txt next to the save
 * slots (one "key value" per line, unknown keys ignored):
 *
 *   last_slot 2        slot played last (highlighted on the slot screen)
 *   music_volume 7     0..10
 *   sound_volume 8     0..10 (sound effects)
 *   fullscreen 0       0 / 1
 *   screen_shake 1     0 / 1: the scene shakes on crits, boss kills, deaths
 *   damage_numbers 1   0 / 1: floating damage and healing numbers
 *   damage_meter 0     0 / 1: the per-member meter in the scene's corner
 *   auto_boon 0        0 / 1: pick a random boon after each boss instead of asking
 *   meter_mode 0       0 damage, 1 healing, 2 absorbs (see damage_meter.h)
 * ========================================================================== */

#include <stdbool.h>

#define SETTINGS_VOLUME_MAX  10
#define SETTINGS_METER_MODES 3 /* keep equal to METER_MODE_COUNT */

typedef struct {
    int  last_slot;     /**< 0-based, -1 = none */
    int  music_volume;  /**< 0..SETTINGS_VOLUME_MAX */
    int  sound_volume;  /**< 0..SETTINGS_VOLUME_MAX */
    bool fullscreen;
    bool screen_shake;
    bool damage_numbers;
    bool damage_meter;
    bool auto_boon;
    int  meter_mode;    /**< MeterMode */
} Settings;

/** Defaults, then whatever `dir`/settings.txt contains. */
void settings_load(Settings *s, const char *dir);
void settings_save(const Settings *s, const char *dir);

#endif
