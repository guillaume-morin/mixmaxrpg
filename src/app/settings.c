/* app/settings.c -- see settings.h. */

#include "app/settings.h"

#include "app/slots.h"

#include <stdio.h>

static int clamp_volume(int v) {
    return v < 0 ? 0 : (v > SETTINGS_VOLUME_MAX ? SETTINGS_VOLUME_MAX : v);
}

void settings_load(Settings *s, const char *dir) {
    s->last_slot    = -1;
    s->music_volume = 6;
    s->sound_volume = 8;
    s->fullscreen   = false;
    s->screen_shake   = true;
    s->damage_numbers = true;
    s->damage_meter   = false;
    s->auto_boon      = false;
    s->meter_mode     = 0;

    char path[600];
    snprintf(path, sizeof(path), "%ssettings.txt", dir);
    FILE *f = fopen(path, "r");
    if (!f) return;
    char line[128];
    while (fgets(line, sizeof(line), f)) {
        int n = 0;
        if (sscanf(line, "last_slot %d", &n) == 1) {
            s->last_slot = (n >= 1 && n <= SLOT_COUNT) ? n - 1 : -1;
        } else if (sscanf(line, "music_volume %d", &n) == 1) {
            s->music_volume = clamp_volume(n);
        } else if (sscanf(line, "sound_volume %d", &n) == 1) {
            s->sound_volume = clamp_volume(n);
        } else if (sscanf(line, "fullscreen %d", &n) == 1) {
            s->fullscreen = n != 0;
        } else if (sscanf(line, "screen_shake %d", &n) == 1) {
            s->screen_shake = n != 0;
        } else if (sscanf(line, "damage_numbers %d", &n) == 1) {
            s->damage_numbers = n != 0;
        } else if (sscanf(line, "damage_meter %d", &n) == 1) {
            s->damage_meter = n != 0;
        } else if (sscanf(line, "auto_boon %d", &n) == 1) {
            s->auto_boon = n != 0;
        } else if (sscanf(line, "meter_mode %d", &n) == 1) {
            s->meter_mode = (n >= 0 && n < SETTINGS_METER_MODES) ? n : 0;
        }
    }
    fclose(f);
}

void settings_save(const Settings *s, const char *dir) {
    char path[600];
    snprintf(path, sizeof(path), "%ssettings.txt", dir);
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "last_slot %d\n", s->last_slot >= 0 ? s->last_slot + 1 : 0);
    fprintf(f, "music_volume %d\n", s->music_volume);
    fprintf(f, "sound_volume %d\n", s->sound_volume);
    fprintf(f, "fullscreen %d\n", s->fullscreen ? 1 : 0);
    fprintf(f, "screen_shake %d\n", s->screen_shake ? 1 : 0);
    fprintf(f, "damage_numbers %d\n", s->damage_numbers ? 1 : 0);
    fprintf(f, "damage_meter %d\n", s->damage_meter ? 1 : 0);
    fprintf(f, "auto_boon %d\n", s->auto_boon ? 1 : 0);
    fprintf(f, "meter_mode %d\n", s->meter_mode);
    fclose(f);
}
