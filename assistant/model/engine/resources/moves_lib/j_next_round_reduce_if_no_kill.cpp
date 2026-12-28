 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j217_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[1];
    if (owner < 0 || owner > 1 || pct < 0) {
        return EffectResult::kOk;
    }
    int(&slots)[2][4] = ctx->ws.damage_reduce_add;
    for (int i = 0; i < 4; ++i) {
        if (slots[owner][i] == 0) {
            slots[owner][i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1548_reduce_if_no_kill(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1548, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1548, args,
                     "1548 布局=[owner,target,减伤%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1548, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(pct >= 0, 1548, args, "需要 减伤% >= 0");
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1548, 0, owner, -1, EffectArgs(std::vector<int>{owner, pct}),
                     [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                         if (!c || !a.int_args || a.int_count < 2) {
                             return EffectResult::kOk;
                         }
                         const int self = a.int_args[0];
                         const int val = a.int_args[1];
                         if (c->getPet(1 - self).hp <= 0) {
                             return EffectResult::kOk;    
                         }
                         register_next_rounds_effect(
                             c, State::BATTLE_ROUND_START, self, 1548,  1,
                             {self, val}, &j217_reduce_tick);
                         return EffectResult::kOk;
                     });
         
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1548;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1548, effect_1548_reduce_if_no_kill)
