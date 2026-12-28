 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j119_delayed_full_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int deadline = args.int_args[1];
    if (owner < 0 || owner > 1 || ctx->roundCount < deadline) {
        return EffectResult::kOk;    
    }
    (void)heal_max_hp_fraction(ctx, owner, 1);
    return EffectResult::kOk;
}

 
 
EffectResult effect_704_cond_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 704, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 704, args,
                     "704 布局=[owner,target,点数,阈值]");
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && amount > 0 && threshold > 0, 704, args,
                     "需要 owner∈{0,1} 点数/阈值>0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp < threshold) {
        (void)heal_max_hp_fraction(ctx, owner, 1);    
    } else {
        (void)g_core->heal_amount(ctx, owner, amount);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1635_delayed_full_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1635, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1635, args,
                     "1635 布局=[owner,target,点数,回合]");
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && amount > 0 && rounds > 0, 1635, args,
                     "需要 owner∈{0,1} 点数/回合>0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, amount);    
    const int deadline = ctx->roundCount + rounds;
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1635, rounds,
                                      std::vector<int>{owner, deadline},
                                      &j119_delayed_full_heal_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(704, effect_704_cond_heal)
SKILL_EFFECT(1635, effect_1635_delayed_full_heal)
