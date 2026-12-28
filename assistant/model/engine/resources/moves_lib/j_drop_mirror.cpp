 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j162_740_mirror_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_drop || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = 1 - self;
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (c->ability_levels[self][i] < 0) {
            (void)g_core->stat_drop(c, opp, i, -c->ability_levels[self][i], self);
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_740_drop_mirror(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 740, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 740, args,
                     "740 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     740, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 740, args, "需要 回合 > 0");
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 740, rounds, {owner},
                          &j162_740_mirror_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(740, effect_740_drop_mirror)
