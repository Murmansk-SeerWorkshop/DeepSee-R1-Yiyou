 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1828_clear_shields_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1828, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1828, args,
                     "1828 布局=[owner,target,百分比]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1828, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(pct >= 0, 1828, args, "需要 百分比 >= 0");
    ElfPet& foe = ctx->getPet(target);
     
    const int removed = foe.shield_bank_.total() + foe.hood_bank_.total();
    if (removed <= 0) {
        return EffectResult::kOk;    
    }
    foe.shield_bank_.clear();
    foe.hood_bank_.clear();
    ctx->event_center_.emit(
        BattleEvent{EventType::EVENT_SHIELD_BROKEN, owner, target, removed});
    const int value = removed * pct / 100;
    if (value > 0 && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, value, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1828, effect_1828_clear_shields_pink)
