 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 657;

 
void k287_read_row(BattleContext* ctx, int owner, int& gate_code, int& denom) {
    gate_code = static_cast<int>(AbnormalStatusId::Burn);
    denom = 4;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        gate_code = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        denom = db[1];
    }
}

 
EffectResult k287_657_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->has_active_anomaly || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    int gate_code = static_cast<int>(AbnormalStatusId::Burn);
    int denom = 4;
    k287_read_row(ctx, owner, gate_code, denom);
    if (!g_core->has_active_anomaly(ctx, opp, gate_code)) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(opp, ImmunityType::STAT_BOOST, coverage_all(),
                         0,  1,  0,
                         false, EffectScope::ON_STAGE,
                         0,  kMarkId);
     
    (void)g_core->drain_hp(ctx, owner, opp, denom);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k287_657_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
