 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>
#include <vector>

namespace {

 
EffectResult effect_910_kill_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp > 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->seal_skill(ctx,  self,  opp,  910,
                              true,  false,  0,
                              rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

EffectResult effect_910_seal_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(910, 0, self, 1, EffectArgs(std::vector<int>{self, opp, rounds}),
                 &effect_910_kill_bridge);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 910;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(910, effect_910_seal_on_kill);
