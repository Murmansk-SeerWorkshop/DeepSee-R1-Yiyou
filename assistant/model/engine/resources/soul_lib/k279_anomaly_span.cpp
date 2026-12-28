 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 

EffectResult soulmark_279_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 279)) {
        return EffectResult::kOk;
    }
    ctx->anomaly_duration_cap[owner] = 1;    
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(279, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_279_round_start)});
