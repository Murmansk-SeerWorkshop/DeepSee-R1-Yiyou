 
#include "common.h"

#include <primitives/battle_primitives.h>
#include <numerical-calculation/calculation.h>

namespace {

constexpr int k1718AuditBase = 990171800;    

 
 
EffectResult effect_1718_second_move_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1718, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1718, args,
                     "1718 布局=[owner,target,pct,extra]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int extra = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1718, args, "需要 owner/target ∈ {0,1}");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    const bool higher = ctx->getPet(target).hp > ctx->getPet(owner).hp;
    const int total = pct + (higher ? extra : 0);
    ctx->ws.damage_add_pct[owner] += total;
    ctx->plugin_storage[k1718AuditBase + owner * 2] = 100 + total;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1718, effect_1718_second_move_boost)
