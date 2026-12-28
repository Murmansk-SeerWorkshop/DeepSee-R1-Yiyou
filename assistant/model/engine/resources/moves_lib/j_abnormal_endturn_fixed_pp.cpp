 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1731AuditBase = 990173100;    

bool j199_any_side_in_condition(const BattleContext* ctx, int self, int opp) {
    if (ctx->has_any_active_abnormal_status(self)
        || ctx->has_any_active_abnormal_status(opp)) {
        return true;    
    }
    for (int side = 0; side <= 1; ++side) {
        for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
            if (ctx->ability_levels[side][slot] < 0) {
                return true;    
            }
        }
    }
    return false;
}

 
 
EffectResult effect_1731_endturn_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    const int pp_points = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp
        || amount <= 0 || pp_points <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < args.int_args[4] || !j199_any_side_in_condition(ctx, self, opp)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, amount);
    }
    if (g_core && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, opp, pp_points);
    }
    const auto it = ctx->plugin_storage.find(k1731AuditBase + self);
    const int ticks = (it == ctx->plugin_storage.end()) ? 0 : any_int_or(it->second);
    ctx->plugin_storage[k1731AuditBase + self] = ticks + 1;
    return EffectResult::kOk;
}

 
EffectResult effect_1731_abnormal_endturn_fixed_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1731, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1731, args,
                     "1731 布局=[owner,target,回合,固伤,削PP]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    const int pp_points = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1731, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0 && pp_points > 0, 1731, args,
                     "需要 回合/固伤/削PP > 0");
    register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_2, self, 1731, rounds,
                          {self, opp, amount, pp_points, ctx->round_effect_start_round(self, rounds)},
                          &effect_1731_endturn_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1731, effect_1731_abnormal_endturn_fixed_pp)
