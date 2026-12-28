 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 299;
constexpr int kBurn = static_cast<int>(AbnormalStatusId::Burn);       
constexpr int kFear = static_cast<int>(AbnormalStatusId::Fear);       

 
EffectResult k254_299_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    if (!g_core->has_active_anomaly(ctx, opp, kFear)) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly(ctx, opp, kBurn, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k254_299_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
