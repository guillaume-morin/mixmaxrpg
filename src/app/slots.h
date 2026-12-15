#ifndef MMR_APP_SLOTS_H
#define MMR_APP_SLOTS_H

/* ============================================================================
 * app/slots.h -- the three save slots.
 *
 * Files, all in one folder (SDL pref path, or $MMR_SAVE_DIR):
 *   save_1.txt, save_2.txt, save_3.txt   one Guild per slot (sim/save.c format)
 *   settings.txt                         options + last slot (app/settings.c)
 *
 * Migration, done once at startup:
 *   - saves from the old "incremental" pref folder are copied over when the
 *     MinMaxRPG folder is empty (the old folder is kept as a backup);
 *   - a v0.1 single save (save.txt) is moved to slot 1 if slot 1 is free.
 *
 * Slot indices are 0-based in code and shown 1-based to the player.
 * ========================================================================== */

#include "sim/guild.h"

#include <stdbool.h>
#include <stddef.h>

#define SLOT_COUNT 3

typedef enum {
    SLOT_EMPTY,
    SLOT_OK,
    SLOT_CORRUPT, /**< file exists but cannot be read: never overwritten silently */
} SlotState;

typedef struct {
    SlotState state;
    Guild     guild;  /**< summary data, valid when state == SLOT_OK */
} SlotInfo;

typedef struct {
    char     dir[512];          /**< ends with a path separator */
    SlotInfo info[SLOT_COUNT];
} Slots;

/** Resolve the folder, migrate old saves, read the slot summaries. */
void slots_init(Slots *s);
/** Re-read every slot file (after saving or deleting). */
void slots_refresh(Slots *s);
void slots_path(const Slots *s, int slot, char *out, size_t size);
bool slots_delete(Slots *s, int slot);

#endif
