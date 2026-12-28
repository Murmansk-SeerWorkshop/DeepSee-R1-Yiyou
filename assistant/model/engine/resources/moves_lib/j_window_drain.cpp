 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kGrassElement = 1;    

bool j155_is_grass(const BattleContext* ctx, int side) {
    const int* elem = ctx->ws.view_elementalAttributes[side];
    return elem[0] == kGrassElement || elem[1] == kGrassElement;
}

 
EffectResult j155_max_hp_down_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->reduce_max_hp_pct) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target || chance <= 0 ||
        denom <= 0) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 725, 1, owner, target, chance)) {
        return EffectResult::kOk;
    }
    (void)g_core->reduce_max_hp_pct(ctx, target, ctx->on_stage[target], 100 / denom,
                                     1);
    return EffectResult::kOk;
}

 
 
EffectResult effect_725_max_hp_down_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 725, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 725, args,
                     "725 布局=[owner,target,回合,概率,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     725, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0 && denom > 0, 725, args,
                     "需要 回合/概率/分母 > 0");
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 725, rounds,
                                      std::vector<int>{owner, target, chance, denom},
                                      &j155_max_hp_down_tick);
    return EffectResult::kOk;
}

 
EffectResult j155_parasite_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target) {
        return EffectResult::kOk;
    }
    if (j155_is_grass(ctx, target)) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp(ctx, owner, target,  8);
    return EffectResult::kOk;
}

 
 
EffectResult effect_13_parasite_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 13, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 13, args,
                     "13 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     13, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 13, args, "需要 回合 > 0");
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 13, rounds,
                                      std::vector<int>{owner, target},
                                      &j155_parasite_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(725, effect_725_max_hp_down_window)
SKILL_EFFECT(13, effect_13_parasite_window)
