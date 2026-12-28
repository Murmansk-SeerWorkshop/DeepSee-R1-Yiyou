 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

 
 
EffectResult effect_2220_atk_take_max(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2220, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2220, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     2220, args, "owner/target 越界");
    auto& attrs = ctx->ws.battle_attrs[self];
    const int pa = attrs[NumericalPropertyIndex::PHYSICAL_ATTACK];
    const int sa = attrs[NumericalPropertyIndex::SPECIAL_ATTACK];
    const int mx = std::max(pa, sa);
    if (pa < mx) {
        attrs[NumericalPropertyIndex::PHYSICAL_ATTACK] = mx;
    }
    if (sa < mx) {
        attrs[NumericalPropertyIndex::SPECIAL_ATTACK] = mx;
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(2220, effect_2220_atk_take_max)
