 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <effects/rule_center.h>
#include <primitives/battle_primitives.h>

namespace {

 
 
 
 
 
 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}


constexpr int kFearId = static_cast<int>(AbnormalStatusId::Fear);    

 
bool opp_has_boost(const BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            return true;
        }
    }
    return false;
}

 
EffectResult k172_808_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->clear_stat_boosts || !g_core->apply_anomaly_checked
        || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 808)) {
        return EffectResult::kOk;
    }
    const int opp = a.opp;
    const HostRow row = host_row(ctx, a, 808);
    bool feared = false;
    if (opp_has_boost(ctx, opp)) {
        (void)g_core->clear_stat_boosts(ctx, opp);
        feared = anomaly_triggered(g_core->apply_anomaly_checked(
            ctx, opp, kFearId, random_anomaly_duration(), owner,
            db_at(row, 0, 50), ChanceSource::SoulMark));
    }
    if (!feared) {
        (void)g_core->fixed_damage(ctx, opp, db_at(row, 1, 300));
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(808, {SOUL_NODE(State::BATTLE_ROUND_START, &k172_808_round_start,
                    false,  false, SoulScope::STAGE,
                    true)});
