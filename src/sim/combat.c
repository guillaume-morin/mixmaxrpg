/* ============================================================================
 * sim/combat.c -- the auto-battle: spawning waves, actions, statuses, deaths
 * and rewards. Combat is fully automatic (openspec/specs/combat); every rule
 * here is deterministic given the Sim RNG.
 *
 * Damage pipeline for an ally hit:
 *
 *   dmg = stats.damage x action factor
 *       x vs-tag bonuses for each status the foe carries
 *       x (1 + Mark bonus)            if the foe is Marked
 *       x (1 + Blessing bonus)        if the attacker is Blessed
 *       x crit multiplier             on crit
 *
 * Statuses are applied AFTER the hit, so the hit that applies Burn does not
 * benefit from "damage vs Burning".
 * ========================================================================== */

#include "sim/internal.h"

#include "sim/balance.h"
#include "sim/defs.h"

#include <math.h>
#include <string.h>

/* --- Helpers --------------------------------------------------------------- */

/** Chance can exceed 1: 1.4 means one guaranteed stack plus a 40% second. */
static int roll_stacks(Sim *sim, float chance) {
    if (chance <= 0.0f) return 0;
    int n = (int)floorf(chance);
    if (rng_chance(&sim->rng, chance - (float)n)) n++;
    return n;
}

static int front_foe(const Run *run) {
    for (int i = 0; i < BAL_MAX_FOES; i++) {
        if (run->foes[i].alive) return i;
    }
    return -1;
}

static int weakest_foe(const Run *run) {
    int best = -1;
    for (int i = 0; i < BAL_MAX_FOES; i++) {
        if (!run->foes[i].alive) continue;
        if (best < 0 || run->foes[i].hp < run->foes[best].hp) best = i;
    }
    return best;
}

static int most_hurt_ally(const Run *run) {
    int    best = -1;
    double best_ratio = 0.999;
    for (int c = 0; c < CLASS_COUNT; c++) {
        const Ally *a = &run->allies[c];
        if (!a->present || !a->alive) continue;
        const double ratio = a->hp / a->stats.max_hp;
        if (ratio < best_ratio) {
            best_ratio = ratio;
            best       = c;
        }
    }
    return best;
}

static int random_alive_ally(Sim *sim) {
    int alive[CLASS_COUNT];
    int n = 0;
    for (int c = 0; c < CLASS_COUNT; c++) {
        if (sim->run.allies[c].present && sim->run.allies[c].alive) alive[n++] = c;
    }
    return n ? alive[rng_int(&sim->rng, n)] : -1;
}

/* --- Rewards and deaths ---------------------------------------------------- */

static void grant_rewards(Sim *sim, const Foe *f, int foe_index) {
    Run   *run   = &sim->run;
    Guild *guild = &sim->guild;

    const Num gold = f->gold * run->party.gold_mult;
    guild_add_gold(guild, gold);
    run->gold_earned += gold;
    sim_emit(sim, EV_GOLD, SIDE_FOE, foe_index, SIDE_FOE, foe_index, gold, -1, 0, false);

    const Num xp = f->xp * run->party.xp_mult;
    run->xp_earned += xp;
    for (int c = 0; c < CLASS_COUNT; c++) {
        if (!run->allies[c].present) continue;
        const int levels = guild_add_xp(guild, (ClassId)c, xp);
        if (levels > 0) {
            run->levels_gained += levels;
            sim_refresh_ally(sim, (ClassId)c);
            sim_emit(sim, EV_LEVEL_UP, SIDE_ALLY, c, SIDE_ALLY, c, 0, -1,
                     guild->members[c].level, false);
        }
    }
}

static void roll_relic(Sim *sim) {
    int candidates[GUILD_MAX_RELICS];
    int n = 0;
    for (int r = 0; r < def_relic_count() && r < GUILD_MAX_RELICS; r++) {
        if (!guild_has_relic(&sim->guild, r)) candidates[n++] = r;
    }
    if (n == 0 || !rng_chance(&sim->rng, BAL_RELIC_DROP_CHANCE)) return;

    const int relic = candidates[rng_int(&sim->rng, n)];
    guild_add_relic(&sim->guild, relic);
    sim->run.relics_found++;
    sim_refresh_all(sim);
    sim_emit(sim, EV_RELIC, SIDE_FOE, 0, SIDE_FOE, 0, 0, def_relic(relic)->tag, relic, false);
}

static void kill_foe(Sim *sim, int i) {
    Foe *f = &sim->run.foes[i];
    f->alive = false;
    f->hp    = 0;
    sim->run.kills++;
    sim_emit(sim, EV_DIED, SIDE_FOE, i, SIDE_FOE, i, 0, -1, f->boss ? 1 : 0, false);
    grant_rewards(sim, f, i);
    if (f->boss) roll_relic(sim);
}

static void damage_foe(Sim *sim, int i, Num dmg, int src, int tag, bool crit) {
    Foe *f = &sim->run.foes[i];
    if (!f->alive || dmg <= 0) return;
    f->hp -= dmg;
    sim_emit(sim, EV_DAMAGE, SIDE_ALLY, src, SIDE_FOE, i, dmg, tag, 0, crit);
    if (f->hp <= 0) kill_foe(sim, i);
}

static void damage_ally(Sim *sim, int c, Num dmg, int foe) {
    Ally *a = &sim->run.allies[c];
    if (!a->alive || dmg <= 0) return;
    Num rest = dmg;
    if (a->shield > 0) {
        const Num absorbed = a->shield < rest ? a->shield : rest;
        a->shield -= absorbed;
        rest      -= absorbed;
        sim_emit(sim, EV_ABSORB, SIDE_ALLY, a->shield_giver, SIDE_ALLY, c, absorbed, TAG_SHIELD, 0,
                 false);
    }
    a->hp -= rest;
    sim_emit(sim, EV_DAMAGE, SIDE_FOE, foe, SIDE_ALLY, c, dmg, -1, 0, false);
    if (a->hp <= 0) {
        a->hp     = 0;
        a->shield = 0;
        a->alive  = false;
        sim_emit(sim, EV_DIED, SIDE_FOE, foe, SIDE_ALLY, c, 0, -1, 0, false);
    }
}

/* --- Statuses -------------------------------------------------------------- */

static void give_shield(Sim *sim, int giver, int target) {
    const Ally *g = &sim->run.allies[giver];
    Ally       *t = &sim->run.allies[target];
    const Num amount = t->stats.max_hp * BAL_SHIELD_FRAC * g->stats.tag_power[TAG_SHIELD];
    t->shield += amount;
    t->shield_giver = giver;
    if (t->shield > t->stats.max_hp) t->shield = t->stats.max_hp;
    sim_emit(sim, EV_SHIELD, SIDE_ALLY, giver, SIDE_ALLY, target, amount, TAG_SHIELD, 0, false);
}

static void give_blessing(Sim *sim, int giver, int target) {
    const Ally *g = &sim->run.allies[giver];
    Ally       *t = &sim->run.allies[target];
    t->bless_timer = BAL_BLESS_DURATION;
    const float bonus = BAL_BLESS_BONUS * g->stats.tag_power[TAG_BLESSING];
    if (bonus > t->bless_bonus) t->bless_bonus = bonus;
    sim_emit(sim, EV_STATUS, SIDE_ALLY, giver, SIDE_ALLY, target, 0, TAG_BLESSING, 0, false);
}

static void apply_foe_statuses(Sim *sim, int c, int i, Num base_dmg) {
    const MemberStats *s = &sim->run.allies[c].stats;
    Foe               *f = &sim->run.foes[i];
    if (!f->alive) return;

    int n = roll_stacks(sim, s->tag_chance[TAG_BURN]);
    if (n > 0) {
        f->burn_stacks = f->burn_stacks + n > BAL_BURN_MAX_STACKS ? BAL_BURN_MAX_STACKS
                                                                  : f->burn_stacks + n;
        const Num per = base_dmg * BAL_BURN_DMG_FRAC * s->tag_power[TAG_BURN];
        if (per > f->burn_dmg) f->burn_dmg = per;
        f->burn_src = c;
        sim_emit(sim, EV_STATUS, SIDE_ALLY, c, SIDE_FOE, i, n, TAG_BURN, f->burn_stacks, false);
    }
    n = roll_stacks(sim, s->tag_chance[TAG_BLEED]);
    if (n > 0) {
        f->bleed_stacks = f->bleed_stacks + n > BAL_BLEED_MAX_STACKS ? BAL_BLEED_MAX_STACKS
                                                                     : f->bleed_stacks + n;
        const Num per = base_dmg * BAL_BLEED_DMG_FRAC * s->tag_power[TAG_BLEED];
        if (per > f->bleed_dmg) f->bleed_dmg = per;
        f->bleed_src = c;
        sim_emit(sim, EV_STATUS, SIDE_ALLY, c, SIDE_FOE, i, n, TAG_BLEED, f->bleed_stacks, false);
    }
    if (roll_stacks(sim, s->tag_chance[TAG_CHILL]) > 0) {
        f->chill_timer = BAL_CHILL_DURATION;
        sim_emit(sim, EV_STATUS, SIDE_ALLY, c, SIDE_FOE, i, 0, TAG_CHILL, 0, false);
    }
    if (roll_stacks(sim, s->tag_chance[TAG_MARK]) > 0) {
        f->mark_timer = BAL_MARK_DURATION;
        const float bonus = BAL_MARK_BONUS * s->tag_power[TAG_MARK];
        if (bonus > f->mark_bonus) f->mark_bonus = bonus;
        sim_emit(sim, EV_STATUS, SIDE_ALLY, c, SIDE_FOE, i, 0, TAG_MARK, 0, false);
    }
}

/* --- Ally actions ---------------------------------------------------------- */

static double vs_status_mult(const Foe *f, const MemberStats *s) {
    double m = 1.0;
    if (f->burn_stacks > 0)  m *= s->vs_tag[TAG_BURN];
    if (f->bleed_stacks > 0) m *= s->vs_tag[TAG_BLEED];
    if (f->chill_timer > 0)  m *= s->vs_tag[TAG_CHILL];
    if (f->mark_timer > 0)   m *= s->vs_tag[TAG_MARK] * (1.0 + f->mark_bonus);
    return m;
}

static void hit_foe(Sim *sim, int c, int i, float factor) {
    const Ally *a = &sim->run.allies[c];
    const Foe  *f = &sim->run.foes[i];
    if (!f->alive) return;

    const bool crit = rng_chance(&sim->rng, a->stats.crit_chance) != 0;
    const Num  base = a->stats.damage * factor;
    double mult = vs_status_mult(f, &a->stats);
    if (a->bless_timer > 0) mult *= 1.0 + a->bless_bonus;
    if (crit) mult *= a->stats.crit_mult;

    damage_foe(sim, i, base * mult, c, crit ? TAG_CRIT : -1, crit);
    apply_foe_statuses(sim, c, i, base);
}

static void priest_act(Sim *sim, int c) {
    Ally     *p      = &sim->run.allies[c];
    const int target = most_hurt_ally(&sim->run);

    if (target >= 0) {
        Ally *t      = &sim->run.allies[target];
        Num   amount = p->stats.heal;
        if (t->hp + amount > t->stats.max_hp) amount = t->stats.max_hp - t->hp;
        t->hp += amount;
        sim_emit(sim, EV_HEAL, SIDE_ALLY, c, SIDE_ALLY, target, amount, TAG_HEAL, 0, false);
        if (rng_chance(&sim->rng, p->stats.tag_chance[TAG_SHIELD])) give_shield(sim, c, target);
        if (rng_chance(&sim->rng, p->stats.tag_chance[TAG_BLESSING])) give_blessing(sim, c, target);
        return;
    }

    /* Nobody hurt: smite the front foe and maybe bless someone. */
    const int foe = front_foe(&sim->run);
    if (foe >= 0) hit_foe(sim, c, foe, 1.0f);
    if (rng_chance(&sim->rng, p->stats.tag_chance[TAG_BLESSING])) {
        const int t = random_alive_ally(sim);
        if (t >= 0) give_blessing(sim, c, t);
    }
}

static void ally_act(Sim *sim, int c) {
    const ClassDef *cd = def_class((ClassId)c);
    Ally           *a  = &sim->run.allies[c];

    sim_emit(sim, EV_ACTION, SIDE_ALLY, c, SIDE_ALLY, c, 0, -1, 0, false);

    switch (cd->action) {
    case ACTION_STRIKE_FRONT: {
        const int i = front_foe(&sim->run);
        if (i >= 0) hit_foe(sim, c, i, 1.0f);
        if (a->alive && rng_chance(&sim->rng, a->stats.tag_chance[TAG_SHIELD])) give_shield(sim, c, c);
        break;
    }
    case ACTION_HEAL_LOWEST:
        priest_act(sim, c);
        break;
    case ACTION_BLAST_ALL:
        for (int i = 0; i < BAL_MAX_FOES; i++) {
            if (sim->run.foes[i].alive) hit_foe(sim, c, i, cd->aoe_factor);
        }
        break;
    case ACTION_STAB_WEAKEST: {
        const int i = weakest_foe(&sim->run);
        if (i >= 0) hit_foe(sim, c, i, 1.0f);
        break;
    }
    }
}

static void update_allies(Sim *sim, float dt) {
    for (int c = 0; c < CLASS_COUNT; c++) {
        Ally *a = &sim->run.allies[c];
        if (!a->present || !a->alive) continue;

        if (a->bless_timer > 0) {
            a->bless_timer -= dt;
            if (a->bless_timer <= 0) a->bless_bonus = 0;
        }
        a->timer += dt;
        if (a->timer >= a->stats.interval) {
            a->timer -= a->stats.interval;
            if (run_alive_foes(&sim->run) > 0) ally_act(sim, c);
        }
    }
}

/* --- Foe actions ----------------------------------------------------------- */

float combat_enrage_mult(const Run *run) {
    const float over = run->wave_time - BAL_ENRAGE_AFTER;
    return over > 0 ? 1.0f + BAL_ENRAGE_RATE * over : 1.0f;
}

static int foe_pick_target(Sim *sim) {
    /* Taunt: the Warrior is always targeted while standing. */
    const Ally *w = &sim->run.allies[CLASS_WARRIOR];
    if (w->present && w->alive) return CLASS_WARRIOR;
    return random_alive_ally(sim);
}

static void tick_dots(Sim *sim, int i) {
    Foe *f = &sim->run.foes[i];
    const double mark = f->mark_timer > 0 ? 1.0 + f->mark_bonus : 1.0;
    if (f->burn_stacks > 0) {
        damage_foe(sim, i, f->burn_stacks * f->burn_dmg * mark, f->burn_src, TAG_BURN, false);
    }
    if (f->alive && f->bleed_stacks > 0) {
        damage_foe(sim, i, f->bleed_stacks * f->bleed_dmg * mark, f->bleed_src, TAG_BLEED, false);
        f->bleed_stacks--;
        if (f->bleed_stacks == 0) f->bleed_dmg = 0;
    }
}

static void update_foes(Sim *sim, float dt) {
    for (int i = 0; i < BAL_MAX_FOES; i++) {
        Foe *f = &sim->run.foes[i];
        if (!f->alive) continue;

        const float speed = f->chill_timer > 0 ? 1.0f - BAL_CHILL_SLOW : 1.0f;
        if (f->chill_timer > 0) f->chill_timer -= dt;
        if (f->mark_timer > 0) {
            f->mark_timer -= dt;
            if (f->mark_timer <= 0) f->mark_bonus = 0;
        }

        f->dot_timer += dt;
        if (f->dot_timer >= BAL_DOT_INTERVAL) {
            f->dot_timer -= BAL_DOT_INTERVAL;
            tick_dots(sim, i);
            if (!f->alive) continue;
        }

        f->timer += dt * speed;
        if (f->timer >= f->interval) {
            f->timer -= f->interval;
            const int target = foe_pick_target(sim);
            if (target >= 0) {
                sim_emit(sim, EV_ACTION, SIDE_FOE, i, SIDE_ALLY, target, 0, -1, 0, false);
                damage_ally(sim, target, f->attack * combat_enrage_mult(&sim->run), i);
            }
        }
    }
}

/* --- Waves ----------------------------------------------------------------- */

static void spawn_foe(Sim *sim, int slot, const EnemyDef *d, int def_index, bool boss) {
    const Run *run   = &sim->run;
    Foe       *f     = &sim->run.foes[slot];
    const double hp  = pow(BAL_ENEMY_HP_GROWTH, run->depth);
    const double atk = pow(BAL_ENEMY_ATK_GROWTH, run->depth);
    const double rew = pow(BAL_ENEMY_REWARD_GROWTH, run->depth);

    memset(f, 0, sizeof(*f));
    f->alive    = true;
    f->boss     = boss;
    f->def      = def_index;
    f->max_hp   = d->hp * hp * (boss ? BAL_BOSS_HP_MULT : 1.0);
    f->hp       = f->max_hp;
    f->attack   = d->attack * atk * (boss ? BAL_BOSS_ATK_MULT : 1.0);
    f->gold     = d->gold * rew * (boss ? BAL_BOSS_REWARD_MULT : 1.0);
    f->xp       = d->xp * rew * (boss ? BAL_BOSS_REWARD_MULT : 1.0);
    f->interval = d->interval;
    /* Desynchronise foes so they do not all strike on the same frame. */
    f->timer    = rng_float(&sim->rng) * d->interval * 0.5f;
}

void combat_spawn_wave(Sim *sim) {
    Run *run = &sim->run;
    memset(run->foes, 0, sizeof(run->foes));

    int pool = 2 + (run->floor - 1) / 2;
    if (pool > def_enemy_count()) pool = def_enemy_count();

    int slot = 0;
    if (run_is_boss_wave(run)) {
        const int b = (run->floor - 1) % def_boss_count();
        spawn_foe(sim, slot++, def_boss(b), b, true);
        int minions = (run->floor - 1) / 2;
        if (minions > BAL_MAX_FOES - 1) minions = BAL_MAX_FOES - 1;
        for (int m = 0; m < minions; m++) {
            const int e = rng_int(&sim->rng, pool);
            spawn_foe(sim, slot++, def_enemy(e), e, false);
        }
    } else {
        int count = 1 + (run->floor + run->wave - 2) / 2;
        if (count > BAL_MAX_FOES) count = BAL_MAX_FOES;
        for (int n = 0; n < count; n++) {
            const int e = rng_int(&sim->rng, pool);
            spawn_foe(sim, slot++, def_enemy(e), e, false);
        }
    }
    run->wave_time = 0;
    sim_emit(sim, EV_WAVE_START, SIDE_FOE, 0, SIDE_FOE, 0, 0, -1, run->wave,
             run_is_boss_wave(run));
}

void combat_update(Sim *sim, float dt) {
    sim->run.wave_time += dt;
    update_allies(sim, dt);
    update_foes(sim, dt);
}
