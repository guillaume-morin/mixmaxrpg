/* sim/guild.c -- persistent progression rules. See guild.h. */

#include "sim/guild.h"

#include "sim/balance.h"
#include "sim/num.h"

#include <string.h>

void guild_init(Guild *g) {
    memset(g, 0, sizeof(*g));
    g->best_floor = 1;
    for (int c = 0; c < CLASS_COUNT; c++) {
        g->members[c].level = 1;
    }
    bool unused[CLASS_COUNT];
    guild_update_unlocks(g, unused);
}

Num guild_xp_to_next(int level) {
    return num_geometric(BAL_XP_BASE, BAL_XP_GROWTH, level - 1);
}

Num guild_gear_cost(GearSlot slot, int level) {
    const Num base = (slot == GEAR_WEAPON) ? BAL_GEAR_WEAPON_BASE_COST : BAL_GEAR_ARMOR_BASE_COST;
    return num_geometric(base, BAL_GEAR_COST_GROWTH, level);
}

int guild_member_count(const Guild *g) {
    int n = 0;
    for (int c = 0; c < CLASS_COUNT; c++) n += g->members[c].unlocked ? 1 : 0;
    return n;
}

bool guild_has_relic(const Guild *g, int relic) {
    if (relic < 0 || relic >= GUILD_MAX_RELICS) return false;
    return (g->relics >> relic) & 1u;
}

int guild_relic_count(const Guild *g) {
    int n = 0;
    for (int i = 0; i < GUILD_MAX_RELICS; i++) n += guild_has_relic(g, i) ? 1 : 0;
    return n;
}

bool guild_can_rank_skill(const Guild *g, ClassId cls, int skill, const char **why) {
    const char *dummy = NULL;
    if (!why) why = &dummy;
    *why = NULL;

    if ((int)cls < 0 || cls >= CLASS_COUNT || skill < 0 || skill >= SKILLS_PER_CLASS) {
        *why = "Invalid skill";
        return false;
    }
    const Member *m = &g->members[cls];
    if (!m->unlocked) {
        *why = "Not recruited yet";
        return false;
    }
    if (m->skill_rank[skill] >= BAL_SKILL_MAX_RANK) {
        *why = "Max rank";
        return false;
    }
    const int tier = skill % SKILL_TIERS;
    if (tier > 0 && m->skill_rank[skill - 1] < BAL_SKILL_TIER2_REQ) {
        *why = "Needs 3 ranks in the skill above";
        return false;
    }
    if (m->skill_points <= 0) {
        *why = "No skill points (level up)";
        return false;
    }
    return true;
}

bool guild_rank_skill(Guild *g, ClassId cls, int skill) {
    if (!guild_can_rank_skill(g, cls, skill, NULL)) return false;
    Member *m = &g->members[cls];
    m->skill_rank[skill]++;
    m->skill_points--;
    return true;
}

void guild_reset_skills(Guild *g, ClassId cls) {
    if ((int)cls < 0 || cls >= CLASS_COUNT) return;
    Member *m = &g->members[cls];
    for (int s = 0; s < SKILLS_PER_CLASS; s++) {
        m->skill_points += m->skill_rank[s];
        m->skill_rank[s] = 0;
    }
}

bool guild_can_buy_gear(const Guild *g, ClassId cls, GearSlot slot) {
    if ((int)cls < 0 || cls >= CLASS_COUNT || (int)slot < 0 || slot >= GEAR_SLOT_COUNT) return false;
    const Member *m = &g->members[cls];
    return m->unlocked && g->gold >= guild_gear_cost(slot, m->gear_level[slot]);
}

bool guild_buy_gear(Guild *g, ClassId cls, GearSlot slot) {
    if (!guild_can_buy_gear(g, cls, slot)) return false;
    Member *m = &g->members[cls];
    g->gold -= guild_gear_cost(slot, m->gear_level[slot]);
    m->gear_level[slot]++;
    return true;
}

void guild_add_gold(Guild *g, Num amount) {
    g->gold          += amount;
    g->lifetime_gold += amount;
}

int guild_add_xp(Guild *g, ClassId cls, Num amount) {
    Member *m = &g->members[cls];
    if (!m->unlocked) return 0;
    m->xp += amount;
    int gained = 0;
    /* Cap the loop: a huge XP grant must not hang the frame. */
    while (gained < 1000) {
        const Num need = guild_xp_to_next(m->level);
        if (m->xp < need) break;
        m->xp -= need;
        m->level++;
        m->skill_points += BAL_SKILL_POINTS_PER_LVL;
        gained++;
    }
    return gained;
}

void guild_add_relic(Guild *g, int relic) {
    if (relic < 0 || relic >= GUILD_MAX_RELICS) return;
    g->relics |= (1u << relic);
}

int guild_update_unlocks(Guild *g, bool out_new[CLASS_COUNT]) {
    int n = 0;
    for (int c = 0; c < CLASS_COUNT; c++) {
        out_new[c] = false;
        Member *m = &g->members[c];
        if (!m->unlocked && g->best_floor >= def_class((ClassId)c)->unlock_best_floor) {
            m->unlocked = true;
            out_new[c]  = true;
            n++;
        }
    }
    return n;
}
