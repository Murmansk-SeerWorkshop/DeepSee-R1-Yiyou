 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k739AuditBase = 990739100;    

 
EffectResult effect_739_unbeaten_pp_zero_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || chance <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    const bool rolled = roll_skill_percent(*ctx, 739, 0, self, opp, chance);
    int landed = 0;
    if (rolled && g_core && g_core->pp_zero_slot) {
        const int slots = static_cast<int>(ctx->getPet(opp).skills.size());
        for (int i = 0; i < slots; ++i) {
            if (g_core->pp_zero_slot(ctx, opp, i, self) == PpReduceResult::SUCCESS) {
                ++landed;
            }
        }
    }
    ctx->plugin_storage[k739AuditBase + self] = (rolled ? 1000 : 0) + landed;
    return EffectResult::kOk;
}

 
EffectResult effect_739_unbeaten_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 739, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 739, args,
                     "739 布局=[owner,target,概率]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     739, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && chance <= 100, 739, args, "需要 概率∈(0,100]");
    register_round_effect(ctx, State::BATTLE_ROUND_END, self, 739,  1,
                          {self, opp, chance}, &effect_739_unbeaten_pp_zero_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(739, effect_739_unbeaten_pp_zero)
