 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_542_drop_count_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 542, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 542, args,
                     "542 布局=[owner,target,每槽固伤]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int per_slot = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     542, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(per_slot > 0, 542, args, "需要 每槽固伤 > 0");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    int drops = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            ++drops;
        }
    }
    if (drops > 0) {
        (void)g_core->fixed_damage(ctx, opp, drops * per_slot);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_900_lowhp_double_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 900, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 900, args,
                     "900 布局=[owner,target,分母,低体分母]");
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 900, args, "owner 越界");
    EFFECT_ARG_GUARD(denom > 0 && low_denom > 0, 900, args, "需要 分母/低体分母 > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int base = max_hp_of(ctx, self) / denom;
    if (base <= 0) {
        return EffectResult::kOk;
    }
    const int amount = (ctx->getPet(self).hp * low_denom < max_hp_of(ctx, self))
                           ? base * 2    
                           : base;
    (void)g_core->heal_amount(ctx, self, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(542, effect_542_drop_count_fixed)
SKILL_EFFECT(900, effect_900_lowhp_double_heal)
