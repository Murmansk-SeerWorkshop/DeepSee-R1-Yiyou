 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 320;
constexpr int kSpeedSlot = 4;    

 
EffectResult k255_320_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    if (!ctx->has_any_active_abnormal_status(opp)) {
        return EffectResult::kOk;    
    }
    (void)g_core->stat_change(ctx, owner, kSpeedSlot,  1);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k255_320_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
