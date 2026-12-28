#ifndef CHANCE_GATE_LIB_H
#define CHANCE_GATE_LIB_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <fsm/battleContext.h>

namespace chance_gate {

 
 
constexpr int kLiangJieSourceEffectId = 2436;

 
constexpr int kLiangJieThresholdPct = 50;
constexpr int kLiangJieBelowResult = 0;     
constexpr int kLiangJieAboveResult = -1;    

 





inline int grant_liangjie(BattleContext* ctx, int side, int rounds) {
    if (!ctx) {
        return 0;
    }
    return ctx->grant_chance_gate(side, kLiangJieSourceEffectId,
                                  ChanceTag::AnomalyAttach, kLiangJieThresholdPct,
                                  kLiangJieBelowResult, kLiangJieAboveResult,
                                  kChanceSourceAll, rounds, EffectScope::ON_STAGE);
}

 
inline void revoke(BattleContext* ctx, int source_id) {
    if (ctx && source_id > 0) {
        ctx->rule_center_.revoke(source_id);
    }
}

}   

#endif   
