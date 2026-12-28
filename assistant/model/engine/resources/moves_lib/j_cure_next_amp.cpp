 
 
#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult j141_631_round_start_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[1];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[self] += static_cast<float>(pct);    
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_631_cure_next_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 631, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 631, args,
                     "631 布局=[owner,target,消除类型,提升%]");
    const int self = args.int_args[0];
    const int code = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     631, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 631, args, "需要 提升% > 0");
    EFFECT_ARG_GUARD(code == 0 || code == 1, 631, args, "需要消除类型0或1");
    const int cured = code == 0 ? g_core->clear_stat_boosts_as(ctx, args.int_args[1], self)
                                : g_core->clear_stat_drops(ctx, self);
    if (cured <= 0) {
        return EffectResult::kOk;    
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 631,
                                 1, {self, pct}, &j141_631_round_start_tick);
    return EffectResult::kOk;
}

SKILL_EFFECT(631, effect_631_cure_next_amp)
