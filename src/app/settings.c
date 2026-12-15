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
    fclose(f);
}
