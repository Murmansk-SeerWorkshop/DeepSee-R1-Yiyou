 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 644;
constexpr int kImmuneHandle = 64401;    

 
EffectResult k275_644_grant(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,         
                         0,      
                         kImmuneHandle,
                         true,     
                        EffectScope::ON_STAGE,
                         0,
                         kMarkId,
                        ImmunityTier::Ancient);     
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k275_644_grant,
                         false,  false, SoulScope::STAGE,
                         false)});
