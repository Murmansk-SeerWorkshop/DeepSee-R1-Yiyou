 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 323;
constexpr int kBurn = static_cast<int>(AbnormalStatusId::Burn);    
constexpr int kSealHandle = 32301;    

 
EffectResult k311_323_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->seal_skill || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    if (!g_core->has_active_anomaly(ctx, opp, kBurn)) {
        return EffectResult::kOk;    
    }
     
     
     
    (void)g_core->seal_skill(ctx,  owner,  opp,
                              kSealHandle,
                              true,  false,
                              0,  1,
                              true,  -1,
                             EffectScope::ON_STAGE,  false,
                              100,  false);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k311_323_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
