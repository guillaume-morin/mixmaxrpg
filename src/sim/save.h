#ifndef MMR_SIM_SAVE_H
#define MMR_SIM_SAVE_H

/* ============================================================================
 * sim/save.h -- persist the Guild as a small human-readable text file.
 *
 * Format (one record per line, "key values..."):
 *
 *   minmaxrpg-save 1            <- magic + format version
 *                                  ("incremental-save 1" from before the
 *                                  rename is still read)
 *   gold 1234.5
 *   lifetime_gold 99999
 *   best_floor 7
 *   runs 12
 *   relics 5                    <- bit mask
 *   play_seconds 3600.5
 *   saved_at 1765800000         <- Unix time
 *   member <class> <unlocked> <level> <xp> <skill_points> <gear x N> <ranks x M>
 *
 * Unknown keys are ignored, missing keys keep their defaults, so adding a
 * field later does not break old saves. Bump SAVE_VERSION only when a
 * field changes meaning, and migrate in save_read.
 *
 * Only the Guild is saved; a run in progress is not (see run.h).
 * ========================================================================== */

#include "sim/guild.h"

#define SAVE_VERSION 1

typedef enum {
    SAVE_OK,
    SAVE_NO_FILE,   /**< nothing to load: fresh start */
    SAVE_IO_ERROR,
    SAVE_BAD_FORMAT,
} SaveResult;

/** `now_unix` is stored as saved_at (pass 0 if unknown). */
SaveResult save_write(const Guild *g, const char *path, int64_t now_unix);
/** On anything but SAVE_OK, *g is left as a fresh guild_init() state. */
SaveResult save_read(Guild *g, const char *path);
/** Delete a save file. Deleting a file that does not exist is SAVE_OK. */
SaveResult save_delete(const char *path);

#endif
