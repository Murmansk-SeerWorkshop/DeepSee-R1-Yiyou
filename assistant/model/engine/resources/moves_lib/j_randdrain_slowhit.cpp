#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

#include <cstdlib>

namespace {

 
 
EffectResult effect_140_random_fraction_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 140, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 140, args,
                     "140 布局=[owner,target,上界分母,下界分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int max_denom = args.int_args[2];
    const int min_denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     140, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(min_denom > 0 && max_denom >= min_denom, 140, args,
                     "需要 1 <= 下界分母 <= 上界分母");
    const int denom = choose_skill_range(*ctx, 140, 0, owner, target, min_denom, max_denom,
                                         ChanceSingleton::SkipDraw);
    const int cur = ctx->getPet(target).hp;    
    const int amount = cur / denom;
    if (amount > 0 && cur > 0 && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult j73_409_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    const int delta = args.int_args[2];
    const int r0 = args.int_args[3];
    const int rounds = args.int_args[4];
    if (delta == 0 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount <= r0 || ctx->roundCount > r0 + rounds - 1) {
        return EffectResult::kOk;    
    }
    (void)g_core->stat_change(ctx, target,  4, delta);
    (void)g_core->stat_change(ctx, target,  5, delta);
    return EffectResult::kOk;
}

 
 
EffectResult effect_409_speed_hit_down_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 409, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 409, args,
                     "409 布局=[owner,target,回合,幅度]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     409, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && delta != 0, 409, args, "需要 回合>0 且幅度≠0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
     
    (void)g_core->stat_change(ctx, target, 4, delta);
    (void)g_core->stat_change(ctx, target, 5, delta);
     
     
     
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_END, owner, 409, rounds - 1,
                                    {owner, target, delta, ctx->roundCount, rounds},
                                    &j73_409_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(140, effect_140_random_fraction_drain)
SKILL_EFFECT(409, effect_409_speed_hit_down_window)
