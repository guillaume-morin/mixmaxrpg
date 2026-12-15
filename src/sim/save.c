/* ============================================================================
 * sim/save.c -- text save format. See save.h.
 *
 * Writes go to "<path>.tmp" first and are renamed over the real file, so a
 * crash mid-write never corrupts the previous save.
 * ========================================================================== */

#include "sim/save.h"

#include <stdio.h>
#include <string.h>

SaveResult save_write(const Guild *g, const char *path, int64_t now_unix) {
    char tmp[1024];
    if (snprintf(tmp, sizeof(tmp), "%s.tmp", path) >= (int)sizeof(tmp)) return SAVE_IO_ERROR;

    FILE *f = fopen(tmp, "w");
    if (!f) return SAVE_IO_ERROR;

    fprintf(f, "minmaxrpg-save %d\n", SAVE_VERSION);
    fprintf(f, "gold %.17g\n", g->gold);
    fprintf(f, "lifetime_gold %.17g\n", g->lifetime_gold);
    fprintf(f, "best_floor %d\n", g->best_floor);
    fprintf(f, "runs %d\n", g->runs_started);
    fprintf(f, "relics %u\n", (unsigned)g->relics);
    fprintf(f, "play_seconds %.3f\n", g->play_seconds);
    fprintf(f, "saved_at %lld\n", (long long)now_unix);
    for (int c = 0; c < CLASS_COUNT; c++) {
        const Member *m = &g->members[c];
        fprintf(f, "member %d %d %d %.17g %d", c, m->unlocked ? 1 : 0, m->level, m->xp,
                m->skill_points);
        for (int s = 0; s < GEAR_SLOT_COUNT; s++) fprintf(f, " %d", m->gear_level[s]);
        for (int s = 0; s < SKILLS_PER_CLASS; s++) fprintf(f, " %d", m->skill_rank[s]);
        fprintf(f, "\n");
    }

    const bool ok = !ferror(f);
    if (fclose(f) != 0 || !ok) {
        remove(tmp);
        return SAVE_IO_ERROR;
    }
    /* rename() over an existing file fails on Windows: remove first. */
    remove(path);
    if (rename(tmp, path) != 0) return SAVE_IO_ERROR;
    return SAVE_OK;
}

static bool parse_member(Guild *g, const char *line) {
    int c = 0, unlocked = 0, level = 1, sp = 0, used = 0;
    double xp = 0;
    if (sscanf(line, "member %d %d %d %lf %d%n", &c, &unlocked, &level, &xp, &sp, &used) < 5) {
        return false;
    }
    if (c < 0 || c >= CLASS_COUNT) return true; /* unknown class: skip, not fatal */

    Member *m = &g->members[c];
    m->unlocked     = unlocked != 0;
    m->level        = level < 1 ? 1 : level;
    m->xp           = xp;
    m->skill_points = sp < 0 ? 0 : sp;

    const char *p = line + used;
    int values[GEAR_SLOT_COUNT + SKILLS_PER_CLASS] = {0};
    const int want = GEAR_SLOT_COUNT + SKILLS_PER_CLASS;
    for (int i = 0; i < want; i++) {
        int n = 0;
        if (sscanf(p, " %d%n", &values[i], &n) != 1) break; /* older save: fewer fields */
        p += n;
    }
    for (int s = 0; s < GEAR_SLOT_COUNT; s++) m->gear_level[s] = values[s] < 0 ? 0 : values[s];
    for (int s = 0; s < SKILLS_PER_CLASS; s++) {
        const int r = values[GEAR_SLOT_COUNT + s];
        m->skill_rank[s] = r < 0 ? 0 : r;
    }
    return true;
}

SaveResult save_read(Guild *g, const char *path) {
    guild_init(g);

    FILE *f = fopen(path, "r");
    if (!f) return SAVE_NO_FILE;

    char line[512];
    int  version = 0;
    /* "incremental-save" is the magic used before the game was renamed. */
    const bool magic = fgets(line, sizeof(line), f) &&
                       (sscanf(line, "minmaxrpg-save %d", &version) == 1 ||
                        sscanf(line, "incremental-save %d", &version) == 1);
    if (!magic || version < 1 || version > SAVE_VERSION) {
        fclose(f);
        return SAVE_BAD_FORMAT;
    }

    Guild loaded;
    guild_init(&loaded);
    bool  ok = true;
    while (ok && fgets(line, sizeof(line), f)) {
        double   d = 0;
        int      i = 0;
        unsigned u = 0;
        long long ll = 0;
        if (sscanf(line, "gold %lf", &d) == 1)               loaded.gold = d;
        else if (sscanf(line, "lifetime_gold %lf", &d) == 1) loaded.lifetime_gold = d;
        else if (sscanf(line, "best_floor %d", &i) == 1)     loaded.best_floor = i < 1 ? 1 : i;
        else if (sscanf(line, "runs %d", &i) == 1)           loaded.runs_started = i;
        else if (sscanf(line, "relics %u", &u) == 1)         loaded.relics = u;
        else if (sscanf(line, "play_seconds %lf", &d) == 1)  loaded.play_seconds = d < 0 ? 0 : d;
        else if (sscanf(line, "saved_at %lld", &ll) == 1)    loaded.saved_at = (int64_t)ll;
        else if (strncmp(line, "member ", 7) == 0)           ok = parse_member(&loaded, line);
        /* anything else: unknown key from a newer build, ignore */
    }
    fclose(f);
    if (!ok) return SAVE_BAD_FORMAT;

    /* The Warrior is always available, whatever the file says. */
    bool unused[CLASS_COUNT];
    guild_update_unlocks(&loaded, unused);
    *g = loaded;
    return SAVE_OK;
}

SaveResult save_delete(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return SAVE_OK;
    fclose(f);
    return remove(path) == 0 ? SAVE_OK : SAVE_IO_ERROR;
}
