 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k888AuditBase = 990888100;    

 
EffectResult effect_888_endturn_pink_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || denom <= 0) {
        return EffectResult::kOk;
    }
    const int pink = max_hp_of(ctx, opp) / denom;
    if (pink <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k888AuditBase + self] = pink;
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, pink, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_888_low_hp_endturn_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 888, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 888, args,
                     "888 布局=[owner,target,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     888, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 888, args, "需要 分母 > 0");
    if (ctx->getPet(self).hp >= ctx->getPet(opp).hp) {
        return EffectResult::kOk;    
    }
    register_round_effect(ctx, State::BATTLE_ROUND_END, self, 888,  1,
                          {self, opp, denom}, &effect_888_endturn_pink_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(888, effect_888_low_hp_endturn_pink)
