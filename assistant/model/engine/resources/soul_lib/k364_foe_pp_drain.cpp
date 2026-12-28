 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>

namespace {

constexpr int kMarkId = 639;

 
struct HostRow {
    const std::vector<int>* db = nullptr;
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
EffectResult k364_639_pp_drain(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_reduce || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int drain = db_at(row, 0, 1);
    if (drain <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->pp_reduce(ctx, 1 - a.owner, drain);
    return EffectResult::kOk;
}

 
EffectResult k364_639_grant(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1
        || !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    if (db_at(row, 1, 1) == 0) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(a.owner, ImmunityType::STAT_DROP, coverage_all(),
                        0, 0, 63901, true, EffectScope::ON_STAGE,
                        0, kMarkId, ImmunityTier::Modern);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k364_639_grant,
                         false,  true, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_START, &k364_639_pp_drain,
                         false,  false, SoulScope::STAGE,
                         true)});
