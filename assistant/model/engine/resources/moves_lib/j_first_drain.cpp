 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

EffectResult effect_1362_first_mover_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1362, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1362, args, "需要 [owner,target,amount]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1362, args,
                     "owner/target 越界");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    (void)absorb_hp::take(ctx, owner, target, amount, DamageKind::FIXED);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1362, effect_1362_first_mover_drain);
