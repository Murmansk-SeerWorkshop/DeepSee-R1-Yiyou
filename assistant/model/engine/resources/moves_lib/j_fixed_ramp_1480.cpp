 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1480_growing_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1480, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1480, args,
                     "1480 布局=[owner,target,基础,递增,封顶]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1480, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base > 0 && step >= 0 && cap >= 0, 1480, args,
                     "需要 基础>0 且 递增/封顶 ≥0");
     
    auto& slot = ctx->getPet(owner).on_stage_storage[1480];
    if (!slot.has_value()) {
        slot = 0;
    }
    const int used = any_int_or(slot);
    int amount = base + step * used;
    if (cap > 0 && amount > cap) {
        amount = cap;    
    }
    slot = used + 1;
    if (amount > 0 && g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1480, effect_1480_growing_fixed)
