/* ============================================================================
 * app/slots.c -- save slot files and settings. See slots.h.
 * ========================================================================== */

#include "app/slots.h"

#include "sim/save.h"

#include <SDL3/SDL.h>

#include <stdio.h>
#include <string.h>

/* SDL pref path: ~/Library/Application Support/<org>/<app>/ on macOS. */
#define SLOTS_ORG     "MinMaxRPG"
#define SLOTS_APP     "MinMaxRPG"
/* Before the rename (copied over once, see migrate_old_folder). */
#define SLOTS_OLD_ORG "incremental"
#define SLOTS_OLD_APP "incremental"

static bool file_exists(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return false;
    fclose(f);
    return true;
}

static void resolve_dir(Slots *s) {
    const char *override = SDL_getenv("MMR_SAVE_DIR");
    if (override && override[0]) {
        const size_t n = strlen(override);
        const bool   sep = override[n - 1] == '/' || override[n - 1] == '\\';
        snprintf(s->dir, sizeof(s->dir), "%s%s", override, sep ? "" : "/");
        return;
    }
    char *pref = SDL_GetPrefPath(SLOTS_ORG, SLOTS_APP);
    snprintf(s->dir, sizeof(s->dir), "%s", pref ? pref : "");
    SDL_free(pref);
}

static bool copy_file(const char *from, const char *to) {
    FILE *in = fopen(from, "rb");
    if (!in) return false;
    FILE *out = fopen(to, "wb");
    if (!out) {
        fclose(in);
        return false;
    }
    char   buf[4096];
    size_t n;
    bool   ok = true;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
        if (fwrite(buf, 1, n, out) != n) {
            ok = false;
            break;
        }
    }
    fclose(in);
    if (fclose(out) != 0) ok = false;
    return ok;
}

/*
 * The game was first called "incremental": its saves live in the old pref
 * folder. Copy them (not move: the old folder is left as a backup) the
 * first time the renamed game starts with an empty folder.
 */
static void migrate_old_folder(Slots *s) {
    if (SDL_getenv("MMR_SAVE_DIR")) return;
    static const char *const FILES[] = { "save_1.txt", "save_2.txt", "save_3.txt",
                                         "settings.txt", "save.txt" };
    char path[600];
    for (size_t i = 0; i < sizeof(FILES) / sizeof(FILES[0]); i++) {
        snprintf(path, sizeof(path), "%s%s", s->dir, FILES[i]);
        if (file_exists(path)) return; /* new folder already in use */
    }
    char *old = SDL_GetPrefPath(SLOTS_OLD_ORG, SLOTS_OLD_APP);
    if (!old) return;
    int copied = 0;
    for (size_t i = 0; i < sizeof(FILES) / sizeof(FILES[0]); i++) {
        char from[600];
        snprintf(from, sizeof(from), "%s%s", old, FILES[i]);
        snprintf(path, sizeof(path), "%s%s", s->dir, FILES[i]);
        if (file_exists(from) && copy_file(from, path)) copied++;
    }
    if (copied) SDL_Log("slots: copied %d file(s) from %s", copied, old);
    SDL_free(old);
}

static void migrate_single_save(Slots *s) {
    char old_path[600], slot1[600];
    snprintf(old_path, sizeof(old_path), "%ssave.txt", s->dir);
    slots_path(s, 0, slot1, sizeof(slot1));
    if (file_exists(old_path) && !file_exists(slot1)) {
        if (rename(old_path, slot1) == 0) SDL_Log("slots: moved %s to slot 1", old_path);
    }
}

void slots_path(const Slots *s, int slot, char *out, size_t size) {
    snprintf(out, size, "%ssave_%d.txt", s->dir, slot + 1);
}

void slots_refresh(Slots *s) {
    for (int i = 0; i < SLOT_COUNT; i++) {
        char path[600];
        slots_path(s, i, path, sizeof(path));
        const SaveResult r = save_read(&s->info[i].guild, path);
        s->info[i].state = r == SAVE_OK ? SLOT_OK : (r == SAVE_NO_FILE ? SLOT_EMPTY : SLOT_CORRUPT);
    }
}

void slots_init(Slots *s) {
    memset(s, 0, sizeof(*s));
    resolve_dir(s);
    migrate_old_folder(s);
    migrate_single_save(s);
    slots_refresh(s);
}

bool slots_delete(Slots *s, int slot) {
    if (slot < 0 || slot >= SLOT_COUNT) return false;
    char path[600];
    slots_path(s, slot, path, sizeof(path));
    const bool ok = save_delete(path) == SAVE_OK;
    slots_refresh(s);
    return ok;
}
