/* ============================================================================
 * sim/stats.c -- effective stat computation. See stats.h for the stacking
 * rule. Implementation: each source fills a SourceAccum (additive inside the
 * source), then apply_source folds it into the running MemberStats.
 * ========================================================================== */

#include "sim/stats.h"

#include "sim/balance.h"
#include "sim/defs.h"

#include <math.h>
#include <string.h>

typedef struct {
    float stat[STAT_COUNT];
    float tag_power[TAG_COUNT];
    float tag_chance[TAG_COUNT];
    float vs_tag[TAG_COUNT];
} SourceAccum;

/* Working copy with float multipliers; converted to MemberStats at the end. */
typedef struct {
    double stat_mult[STAT_COUNT]; /* for multiplicative stats */
    double stat_add[STAT_COUNT];  /* for additive stats */
    float  tag_power[TAG_COUNT];
    float  tag_chance[TAG_COUNT];
    float  vs_tag[TAG_COUNT];
} Folded;

bool stats_is_additive(StatId stat) {
    return stat == STAT_CRIT_CHANCE || stat == STAT_CRIT_DAMAGE;
}

static void accum_effect(SourceAccum *a, const Effect *e, float scale) {
    const float v = e->value * scale;
    switch (e->kind) {
    case EFFECT_STAT:
        if (e->target >= 0 && e->target < STAT_COUNT) a->stat[e->target] += v;
        break;
    case EFFECT_TAG_POWER:
        if (e->target >= 0 && e->target < TAG_COUNT) a->tag_power[e->target] += v;
        break;
    case EFFECT_TAG_CHANCE:
        if (e->target >= 0 && e->target < TAG_COUNT) a->tag_chance[e->target] += v;
        break;
    case EFFECT_DMG_VS_TAG:
        if (e->target >= 0 && e->target < TAG_COUNT) a->vs_tag[e->target] += v;
        break;
    case EFFECT_NONE:
    default:
        break;
    }
}

static void fold_source(Folded *f, const SourceAccum *a) {
    for (int s = 0; s < STAT_COUNT; s++) {
        if (stats_is_additive((StatId)s)) {
            f->stat_add[s] += a->stat[s];
        } else {
            f->stat_mult[s] *= 1.0 + a->stat[s];
        }
    }
    for (int t = 0; t < TAG_COUNT; t++) {
        f->tag_power[t]  *= 1.0f + a->tag_power[t];
        f->tag_chance[t] += a->tag_chance[t];
        f->vs_tag[t]     *= 1.0f + a->vs_tag[t];
    }
}

static void folded_init(Folded *f) {
    memset(f, 0, sizeof(*f));
    for (int s = 0; s < STAT_COUNT; s++) f->stat_mult[s] = 1.0;
    for (int t = 0; t < TAG_COUNT; t++) {
        f->tag_power[t] = 1.0f;
        f->vs_tag[t]    = 1.0f;
    }
}

/* Relics and boons apply to the whole party; shared by both entry points. */
static void fold_party_sources(Folded *f, const Guild *g, const int *boons, int boon_count) {
    for (int r = 0; r < def_relic_count() && r < GUILD_MAX_RELICS; r++) {
        if (!guild_has_relic(g, r)) continue;
        const RelicDef *rd = def_relic(r);
        SourceAccum a = {0};
        for (int i = 0; i < RELIC_MAX_EFFECTS; i++) accum_effect(&a, &rd->effects[i], 1.0f);
        fold_source(f, &a);
    }
    for (int i = 0; i < boon_count; i++) {
        const BoonDef *bd = def_boon(boons[i]);
        if (!bd) continue;
        SourceAccum a = {0};
        accum_effect(&a, &bd->effect, 1.0f);
        fold_source(f, &a);
    }
}

void stats_compute_member(const Guild *g, ClassId cls, const int *boons, int boon_count,
                          MemberStats *out) {
    memset(out, 0, sizeof(*out));
    const ClassDef     *cd = def_class(cls);
    const SkillTreeDef *tree = def_skill_tree(cls);
    const Member       *m = &g->members[cls];
    if (!cd || !tree) return;

    Folded f;
    folded_init(&f);

    /* Source: skill tree (all nodes add together). */
    {
        SourceAccum a = {0};
        for (int s = 0; s < SKILLS_PER_CLASS; s++) {
            if (m->skill_rank[s] > 0) accum_effect(&a, &tree->skills[s].effect, (float)m->skill_rank[s]);
        }
        fold_source(&f, &a);
    }

    /* Sources: gear. Each slot is its own geometric multiplier. */
    const double weapon = pow(BAL_GEAR_STAT_GROWTH, m->gear_level[GEAR_WEAPON]);
    const double armor  = pow(BAL_GEAR_STAT_GROWTH, m->gear_level[GEAR_ARMOR]);

    fold_party_sources(&f, g, boons, boon_count);

    const double level_mult = 1.0 + BAL_LEVEL_STAT_BONUS * (double)(m->level - 1);

    out->max_hp   = cd->base_hp * level_mult * armor * f.stat_mult[STAT_MAX_HP];
    out->damage   = cd->base_damage * level_mult * weapon * f.stat_mult[STAT_DAMAGE];
    out->heal     = cd->base_heal * level_mult * weapon * f.stat_mult[STAT_HEAL_POWER];
    out->interval = (float)(cd->action_interval / f.stat_mult[STAT_ATTACK_SPEED]);
    if (out->interval < 0.15f) out->interval = 0.15f; /* keep the scene readable */

    out->crit_chance = cd->base_crit + (float)f.stat_add[STAT_CRIT_CHANCE];
    if (out->crit_chance > 1.0f) out->crit_chance = 1.0f;
    out->crit_mult = BAL_BASE_CRIT_MULT + (float)f.stat_add[STAT_CRIT_DAMAGE];

    for (int t = 0; t < TAG_COUNT; t++) {
        out->tag_power[t]  = f.tag_power[t];
        out->vs_tag[t]     = f.vs_tag[t];
        /* A party-wide "+25% Burn chance" only matters for classes whose
         * action can apply Burn (ClassDef.applies). */
        const bool can = (cd->applies & TAG_BIT(t)) != 0;
        out->tag_chance[t] = can ? cd->base_tag_chance[t] + f.tag_chance[t] : 0.0f;
    }
}

void stats_compute_party(const Guild *g, const int *boons, int boon_count, PartyStats *out) {
    Folded f;
    folded_init(&f);
    fold_party_sources(&f, g, boons, boon_count);
    out->gold_mult = (float)f.stat_mult[STAT_GOLD_FIND];
    out->xp_mult   = (float)f.stat_mult[STAT_XP_GAIN];
}
