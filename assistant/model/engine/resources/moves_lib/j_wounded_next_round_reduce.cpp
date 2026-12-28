 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1584AuditBase = 996584100;    

int j259_max_hp(BattleContext* ctx, int side) {
    return ctx->getPet(side).numericalBase[NumericalPropertyIndex::HP];
}

 
EffectResult j259_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[1];
    if (owner < 0 || owner > 1 || pct < 0) {
        return EffectResult::kOk;
    }
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1584_wounded_next_round_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1584, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1584, args,
                     "1584 布局=[owner,target,减伤%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1584, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(pct >= 0, 1584, args, "需要 减伤% >= 0");

    const bool wounded = ctx->getPet(owner).hp < j259_max_hp(ctx, owner);
    ctx->plugin_storage[k1584AuditBase + owner] = wounded ? 1 : 0;
    if (!wounded) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1584,  1,
                                {owner, pct}, &j259_reduce_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1584, effect_1584_wounded_next_round_reduce)
