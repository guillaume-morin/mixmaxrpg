/* ============================================================================
 * tests/test_sim.c -- unit tests for the pure simulation layer.
 *
 * No framework: CHECK() records failures, main() returns non-zero if any
 * check failed. Run with `ctest --test-dir build` or ./build/bin/minmaxrpg_tests.
 * Links only against minmaxrpg_sim (no SDL), which also proves the sim
 * stays independent from the platform layer.
 * ========================================================================== */

#include "sim/balance.h"
#include "sim/defs.h"
#include "sim/num.h"
#include "sim/save.h"
#include "sim/sim.h"
#include "sim/stats.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
static int g_checks   = 0;

#define CHECK(cond)                                                                    \
    do {                                                                               \
        g_checks++;                                                                    \
        if (!(cond)) {                                                                 \
            g_failures++;                                                              \
            fprintf(stderr, "  FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
        }                                                                              \
    } while (0)

#define CHECK_STR(got, want)                                                           \
    do {                                                                               \
        g_checks++;                                                                    \
        if (strcmp((got), (want)) != 0) {                                              \
            g_failures++;                                                              \
            fprintf(stderr, "  FAIL %s:%d: got \"%s\", want \"%s\"\n", __FILE__, __LINE__, \
                    (got), (want));                                                    \
        }                                                                              \
    } while (0)

/* --- num ------------------------------------------------------------------- */

static void test_num_format(void) {
    char b[32];
    num_format(b, sizeof(b), 0);        CHECK_STR(b, "0");
    num_format(b, sizeof(b), 999.9);    CHECK_STR(b, "999");
    num_format(b, sizeof(b), 1234);     CHECK_STR(b, "1.23K");
    num_format(b, sizeof(b), 45600);    CHECK_STR(b, "45.6K");
    num_format(b, sizeof(b), 999999);   CHECK_STR(b, "1.00M");
    num_format(b, sizeof(b), 2.5e9);    CHECK_STR(b, "2.50B");
    num_format(b, sizeof(b), 1e40);     CHECK_STR(b, "1.00e40");
    num_format(b, sizeof(b), -1500);    CHECK_STR(b, "-1.50K");
}

/* --- guild ----------------------------------------------------------------- */

static void test_guild_defaults(void) {
    Guild g;
    guild_init(&g);
    CHECK(g.members[CLASS_WARRIOR].unlocked);
    CHECK(!g.members[CLASS_PRIEST].unlocked);
    CHECK(guild_member_count(&g) == 1);
    CHECK(g.best_floor == 1);
}

static void test_guild_unlock_order(void) {
    Guild g;
    guild_init(&g);
    bool fresh[CLASS_COUNT];
    g.best_floor = def_class(CLASS_PRIEST)->unlock_best_floor;
    CHECK(guild_update_unlocks(&g, fresh) == 1);
    CHECK(fresh[CLASS_PRIEST]);
    CHECK(guild_update_unlocks(&g, fresh) == 0);
    g.best_floor = 99;
    CHECK(guild_update_unlocks(&g, fresh) == 2);
    CHECK(guild_member_count(&g) == CLASS_COUNT);
}

static void test_skill_rules(void) {
    Guild g;
    guild_init(&g);
    const char *why = NULL;
    CHECK(!guild_can_rank_skill(&g, CLASS_WARRIOR, 0, &why));
    CHECK(why != NULL);

    g.members[CLASS_WARRIOR].skill_points = 10;
    CHECK(!guild_rank_skill(&g, CLASS_WARRIOR, 1)); /* tier 2 locked */
    for (int i = 0; i < BAL_SKILL_TIER2_REQ; i++) CHECK(guild_rank_skill(&g, CLASS_WARRIOR, 0));
    CHECK(guild_rank_skill(&g, CLASS_WARRIOR, 1));  /* now open */
    CHECK(g.members[CLASS_WARRIOR].skill_points == 10 - BAL_SKILL_TIER2_REQ - 1);

    for (int i = 0; i < 10; i++) guild_rank_skill(&g, CLASS_WARRIOR, 0);
    CHECK(g.members[CLASS_WARRIOR].skill_rank[0] == BAL_SKILL_MAX_RANK);

    guild_reset_skills(&g, CLASS_WARRIOR);
    CHECK(g.members[CLASS_WARRIOR].skill_points == 10);
    CHECK(g.members[CLASS_WARRIOR].skill_rank[0] == 0);
    CHECK(!guild_rank_skill(&g, CLASS_PRIEST, 0)); /* not recruited */
}

static void test_gear_and_xp(void) {
    Guild g;
    guild_init(&g);
    CHECK(!guild_buy_gear(&g, CLASS_WARRIOR, GEAR_WEAPON));
    g.gold = guild_gear_cost(GEAR_WEAPON, 0);
    CHECK(guild_buy_gear(&g, CLASS_WARRIOR, GEAR_WEAPON));
    CHECK(g.members[CLASS_WARRIOR].gear_level[GEAR_WEAPON] == 1);
    CHECK(g.gold < 1e-9);
    CHECK(guild_gear_cost(GEAR_WEAPON, 1) > guild_gear_cost(GEAR_WEAPON, 0));

    const int lv = guild_add_xp(&g, CLASS_WARRIOR, guild_xp_to_next(1) + guild_xp_to_next(2));
    CHECK(lv == 2);
    CHECK(g.members[CLASS_WARRIOR].level == 3);
    CHECK(g.members[CLASS_WARRIOR].skill_points == 2 * BAL_SKILL_POINTS_PER_LVL);
}

/* --- stats ----------------------------------------------------------------- */

static void test_stats_stacking(void) {
    Guild g;
    guild_init(&g);
    MemberStats base;
    stats_compute_member(&g, CLASS_WARRIOR, NULL, 0, &base);
    CHECK(fabs(base.damage - def_class(CLASS_WARRIOR)->base_damage) < 1e-6);

    /* Find "Fury" (+20% damage) and pick it twice: must be x1.44, not x1.40. */
    int fury = -1;
    for (int i = 0; i < def_boon_count(); i++) {
        if (strcmp(def_boon(i)->name, "Fury") == 0) fury = i;
    }
    CHECK(fury >= 0);
    const int boons[2] = { fury, fury };
    MemberStats two;
    stats_compute_member(&g, CLASS_WARRIOR, boons, 2, &two);
    CHECK(fabs(two.damage / base.damage - 1.44) < 1e-4);

    /* Inside one source (skill tree) ranks add: 5 x 10% = x1.5. */
    g.members[CLASS_WARRIOR].skill_rank[2] = 5; /* Brutal */
    MemberStats tree;
    stats_compute_member(&g, CLASS_WARRIOR, NULL, 0, &tree);
    CHECK(fabs(tree.damage / base.damage - 1.5) < 1e-4);

    /* Party-wide Burn chance must not give the Warrior Burn. */
    CHECK(base.tag_chance[TAG_BURN] == 0.0f);
    MemberStats mage;
    stats_compute_member(&g, CLASS_MAGE, NULL, 0, &mage);
    CHECK(mage.tag_chance[TAG_BURN] > 0.0f);
}

/* --- full runs ------------------------------------------------------------- */

/** Play a run with first-boon picks until it ends; returns floor reached. */
static int auto_run(Sim *sim, float max_seconds) {
    CHECK(sim_start_run(sim));
    const float dt = 1.0f / 60.0f;
    for (float t = 0; t < max_seconds && sim->run.phase != RUN_OVER; t += dt) {
        if (sim->run.phase == RUN_BOON_PICK) CHECK(sim_pick_boon(sim, 0));
        sim_tick(sim, dt);
        events_clear(&sim->events);
    }
    if (sim->run.phase != RUN_OVER) sim_retreat(sim);
    const int floor = sim->run.floor;
    CHECK(sim_leave_run(sim));
    return floor;
}

static void test_run_determinism(void) {
    Sim a, b;
    sim_init(&a, 42);
    sim_init(&b, 42);
    const int fa = auto_run(&a, 600.0f);
    const int fb = auto_run(&b, 600.0f);
    CHECK(fa == fb);
    CHECK(a.guild.gold == b.guild.gold);
    CHECK(a.guild.gold > 0);
    CHECK(a.run.end == RUN_END_WIPE); /* level 1 warrior alone must die eventually */
}

static void test_run_commands(void) {
    Sim s;
    sim_init(&s, 7);
    CHECK(!sim_pick_boon(&s, 0));
    CHECK(!sim_retreat(&s));
    CHECK(sim_start_run(&s));
    CHECK(!sim_start_run(&s));
    CHECK(!sim_buy_gear(&s, CLASS_WARRIOR, GEAR_WEAPON)); /* no shopping mid-run */
    CHECK(sim_retreat(&s));
    CHECK(s.run.end == RUN_END_RETREAT);
    CHECK(sim_leave_run(&s));
    CHECK(s.run.phase == RUN_IDLE);
}

/* The damage meter relies on every ally-side event naming who did it. */
static void test_event_attribution(void) {
    Sim s;
    sim_init(&s, 3);
    s.guild.best_floor = 9;
    bool unused[CLASS_COUNT];
    guild_update_unlocks(&s.guild, unused);
    for (int c = 0; c < CLASS_COUNT; c++) {
        s.guild.members[c].level         = 14 - 2 * c;
        s.guild.members[c].skill_rank[0] = 3;
        s.guild.members[c].skill_rank[1] = 1;
        s.guild.members[c].skill_rank[2] = 2;
    }
    CHECK(sim_start_run(&s));
    int bad = 0, dots = 0, absorbs = 0, heals = 0;
    const float dt = 1.0f / 60.0f;
    for (int i = 0; i < 60 * 300 && s.run.phase != RUN_OVER; i++) {
        if (s.run.phase == RUN_BOON_PICK) sim_pick_boon(&s, 0);
        sim_tick(&s, dt);
        SimEvent ev;
        while (events_pop(&s.events, &ev)) {
            const bool by_ally = ev.actor_side == SIDE_ALLY;
            const bool valid   = ev.actor >= 0 && ev.actor < CLASS_COUNT;
            if (ev.kind == EV_DAMAGE && by_ally) {
                if (!valid) bad++;
                if (ev.tag == TAG_BURN || ev.tag == TAG_BLEED) dots++;
            } else if (ev.kind == EV_ABSORB) {
                if (!by_ally || !valid || ev.amount <= 0) bad++;
                absorbs++;
            } else if (ev.kind == EV_HEAL) {
                if (!by_ally || !valid) bad++;
                heals++;
            }
        }
    }
    CHECK(bad == 0);
    CHECK(dots > 0);
    CHECK(absorbs > 0);
    CHECK(heals > 0);
}

static void test_progression_unlocks(void) {
    /* With plenty of free upgrades the guild must reach the Priest floor. */
    Sim s;
    sim_init(&s, 3);
    s.guild.members[CLASS_WARRIOR].gear_level[GEAR_WEAPON] = 8;
    s.guild.members[CLASS_WARRIOR].gear_level[GEAR_ARMOR]  = 8;
    auto_run(&s, 900.0f);
    CHECK(s.guild.best_floor >= def_class(CLASS_PRIEST)->unlock_best_floor);
    CHECK(s.guild.members[CLASS_PRIEST].unlocked);
}

/* --- save ------------------------------------------------------------------ */

static void test_save_roundtrip(void) {
    const char *path = "minmaxrpg_test_save.txt";
    Guild g;
    guild_init(&g);
    g.gold = 12345.678;
    g.best_floor = 6;
    g.runs_started = 9;
    g.relics = 0x5u;
    g.members[CLASS_PRIEST].unlocked = true;
    g.members[CLASS_PRIEST].level = 4;
    g.members[CLASS_PRIEST].skill_rank[3] = 2;
    g.members[CLASS_PRIEST].gear_level[GEAR_ARMOR] = 3;
    g.play_seconds = 3725.5;
    CHECK(save_write(&g, path, 1765800000) == SAVE_OK);

    Guild r;
    CHECK(save_read(&r, path) == SAVE_OK);
    CHECK(r.gold == g.gold);
    CHECK(r.best_floor == 6);
    CHECK(r.runs_started == 9);
    CHECK(r.relics == 0x5u);
    CHECK(r.members[CLASS_PRIEST].unlocked);
    CHECK(r.members[CLASS_PRIEST].level == 4);
    CHECK(r.members[CLASS_PRIEST].skill_rank[3] == 2);
    CHECK(r.members[CLASS_PRIEST].gear_level[GEAR_ARMOR] == 3);
    CHECK(r.play_seconds > 3725.0 && r.play_seconds < 3726.0);
    CHECK(r.saved_at == 1765800000);
    CHECK(save_delete(path) == SAVE_OK);
    CHECK(save_read(&r, path) == SAVE_NO_FILE);
    CHECK(save_delete(path) == SAVE_OK); /* already gone: still fine */

    CHECK(save_read(&r, "does_not_exist.txt") == SAVE_NO_FILE);
    CHECK(r.members[CLASS_WARRIOR].unlocked);

    /* Saves written before the rename (old magic) still load. */
    FILE *f = fopen(path, "w");
    fputs("incremental-save 1\nbest_floor 4\n", f);
    fclose(f);
    CHECK(save_read(&r, path) == SAVE_OK);
    CHECK(r.best_floor == 4);

    f = fopen(path, "w");
    fputs("garbage\n", f);
    fclose(f);
    CHECK(save_read(&r, path) == SAVE_BAD_FORMAT);
    remove(path);
}

int main(void) {
    struct { const char *name; void (*fn)(void); } tests[] = {
        { "num_format",          test_num_format },
        { "guild_defaults",      test_guild_defaults },
        { "guild_unlock_order",  test_guild_unlock_order },
        { "skill_rules",         test_skill_rules },
        { "gear_and_xp",         test_gear_and_xp },
        { "stats_stacking",      test_stats_stacking },
        { "run_determinism",     test_run_determinism },
        { "run_commands",        test_run_commands },
        { "event_attribution",   test_event_attribution },
        { "progression_unlocks", test_progression_unlocks },
        { "save_roundtrip",      test_save_roundtrip },
    };
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); i++) {
        const int before = g_failures;
        tests[i].fn();
        printf("%-22s %s\n", tests[i].name, g_failures == before ? "ok" : "FAILED");
    }
    printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
