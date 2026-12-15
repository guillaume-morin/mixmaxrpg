/* ============================================================================
 * tools/balance.c -- headless pacing simulator (openspec/specs/tooling).
 *
 * Plays N runs back to back with a simple greedy policy:
 *   - between runs: buy the cheapest gear upgrade until broke, spend skill
 *     points on the first rankable skill;
 *   - during runs: always take the first boon offered.
 * Prints, per run, the floor reached and the guild state, plus the
 * simulated play time. Use it after editing sim/balance.h.
 *
 *   ./build/bin/minmaxrpg_balance [runs] [seed]
 * ========================================================================== */

#include "sim/defs.h"
#include "sim/num.h"
#include "sim/sim.h"

#include <stdio.h>
#include <stdlib.h>

static void spend_everything(Sim *sim) {
    for (int c = 0; c < CLASS_COUNT; c++) {
        for (int s = 0; s < SKILLS_PER_CLASS; s++) {
            while (sim_rank_skill(sim, (ClassId)c, s)) {}
        }
    }
    for (;;) {
        int    best_c = -1, best_s = -1;
        Num    best_cost = 0;
        for (int c = 0; c < CLASS_COUNT; c++) {
            if (!sim->guild.members[c].unlocked) continue;
            for (int s = 0; s < GEAR_SLOT_COUNT; s++) {
                const Num cost = guild_gear_cost((GearSlot)s, sim->guild.members[c].gear_level[s]);
                if (best_c < 0 || cost < best_cost) {
                    best_c = c; best_s = s; best_cost = cost;
                }
            }
        }
        if (best_c < 0 || !sim_buy_gear(sim, (ClassId)best_c, (GearSlot)best_s)) break;
    }
}

int main(int argc, char **argv) {
    const int      runs = argc > 1 ? atoi(argv[1]) : 30;
    const uint64_t seed = argc > 2 ? (uint64_t)strtoull(argv[2], NULL, 10) : 1;

    Sim *sim = malloc(sizeof(Sim));
    if (!sim) return 1;
    sim_init(sim, seed);

    const float dt = 1.0f / 60.0f;
    double total_time = 0;
    printf("run  floor  time(s)  total(min)  members  gold        relics  lvl(W)\n");
    for (int r = 1; r <= runs; r++) {
        spend_everything(sim);
        sim_start_run(sim);
        while (sim->run.phase != RUN_OVER && sim->run.elapsed < 3600.0f) {
            if (sim->run.phase == RUN_BOON_PICK) sim_pick_boon(sim, 0);
            sim_tick(sim, dt);
            events_clear(&sim->events);
        }
        if (sim->run.phase != RUN_OVER) sim_retreat(sim);
        total_time += sim->run.elapsed;
        char gold[32];
        num_format(gold, sizeof(gold), sim->guild.gold);
        printf("%3d  %5d  %7.0f  %10.1f  %7d  %-10s  %6d  %6d\n", r, sim->run.floor,
               sim->run.elapsed, total_time / 60.0, guild_member_count(&sim->guild), gold,
               guild_relic_count(&sim->guild), sim->guild.members[CLASS_WARRIOR].level);
        sim_leave_run(sim);
    }
    free(sim);
    return 0;
}
