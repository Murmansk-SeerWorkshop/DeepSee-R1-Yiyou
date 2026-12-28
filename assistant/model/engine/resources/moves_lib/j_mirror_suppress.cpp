#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>
#include <utility>

namespace {

 
bool j76_has_any_stat_up(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

}   

 
 
EffectResult effect_1245_mirror_suppress(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1245, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1245, args,
                     "1245 布局=[owner,target,zero_count]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int zero_count = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1245, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(zero_count > 0, 1245, args, "需要 zero_count>0");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    bool landed = false;
    if (j76_has_any_stat_up(ctx, owner)) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            const int lv = ctx->ability_levels[owner][i];
            if (lv <= 0) {
                continue;
            }
             
            if (g_core->stat_drop(ctx, target, i, lv, owner) == StatDropResult::SUCCESS) {
                landed = true;
            }
        }
    }
    if (landed) {
        return EffectResult::kOk;
    }
     
    if (!g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    int slots[5] = {0, 1, 2, 3, 4};
    for (int i = 4; i > 0; --i) {
        std::swap(slots[i], slots[choose_skill_range(*ctx, 1245, 0, owner, target, 0, i)]);
    }
    int picked = 0;
    for (int i = 0; i < 5 && picked < zero_count; ++i) {
        if (g_core->pp_zero_slot(ctx, target, slots[i], owner) == PpReduceResult::SUCCESS) {
            ++picked;
        }
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1245, effect_1245_mirror_suppress)
