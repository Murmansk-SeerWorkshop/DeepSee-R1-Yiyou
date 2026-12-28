 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j74_has_any_stat_drop(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

}   

 
 
EffectResult effect_747_negslot_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 747, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 747, args,
                     "747 布局=[owner,target,prio]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 747, args, "owner 越界");
    EFFECT_ARG_GUARD(args.int_args[2] > 0, 747, args, "需要 prio>0");
    if (!j74_has_any_stat_drop(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += args.int_args[2];
    return EffectResult::kOk;
}

SKILL_EFFECT(747, effect_747_negslot_priority)
