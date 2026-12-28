 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j314_1609_amp_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, self, 100);
    return EffectResult::kOk;
}

 
EffectResult j314_1610_seal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    (void)g_core->seal_skill(ctx,  owner,  opp,  1610,
                              true,  false,  0,
                              1,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1608_combo_bird_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1608, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1608, args,
                     "1608 布局=[owner,target,5,10]（J326 起尾部=连击区间行参）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1608,
                     args, "需要 owner/target ∈ {0,1}");
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1608,
                                 1, {owner, opp,  3},
                                &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
EffectResult effect_1609_combo_dog_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1609, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1609, args,
                     "1609 布局=[owner,target,5,10]（J326 起尾部=连击区间行参）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1609,
                     args, "需要 owner/target ∈ {0,1}");
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1609,
                                 1, {owner, opp}, &j314_1609_amp_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1610_combo_bear_seal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1610, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1610, args,
                     "1610 布局=[owner,target,5,10]（J326 起尾部=连击区间行参）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1610,
                     args, "需要 owner/target ∈ {0,1}");
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1610,
                                 1, {owner, opp}, &j314_1610_seal_tick);
    return EffectResult::kOk;
}

SKILL_EFFECT(1608, effect_1608_combo_bird_priority)
SKILL_EFFECT(1609, effect_1609_combo_dog_amp)
SKILL_EFFECT(1610, effect_1610_combo_bear_seal)
