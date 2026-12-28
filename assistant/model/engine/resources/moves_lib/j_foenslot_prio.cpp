 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j91_has_any_stat_drop(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

}   

 
 
EffectResult effect_1243_foen_slot_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1243, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1243, args,
                     "1243 布局=[owner,target]（零参补位）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1243, args, "owner 越界");
    if (!j91_has_any_stat_drop(ctx, 1 - owner)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += 1;
    return EffectResult::kOk;
}

SKILL_EFFECT(1243, effect_1243_foen_slot_priority)
