#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

#include <cstdlib>
#include <vector>

namespace {

 
bool j71_foe_dropped(const BattleContext* ctx, int target) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[target][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1145_both_all_stats_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1145, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1145, args,
                     "1145 布局=[owner,target,提升]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int up = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1145, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(up > 0, 1145, args, "需要 提升 > 0");
    all_stats_up(ctx, owner, up);
    all_stats_up(ctx, target, up);
    return EffectResult::kOk;
}

 
 
EffectResult effect_912_drop_gate_zero_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 912, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 912, args,
                     "912 布局=[owner,target,项数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     912, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(count > 0, 912, args, "需要 项数 > 0");
    if (!j71_foe_dropped(ctx, target)) {
        return EffectResult::kOk;    
    }
    ElfPet& opp_pet = ctx->getPet(target);
    std::vector<int> candidates;
    for (int i = 0; i < static_cast<int>(opp_pet.skills.size()); ++i) {
        if (opp_pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back(i);
        }
    }
    for (int k = 0; k < count && !candidates.empty(); ++k) {
        const int pick = choose_skill_range(*ctx, 912, 0, owner, target, 0, static_cast<int>(candidates.size()) - 1);
        (void)g_core->pp_zero_slot(ctx, target, candidates[pick], owner);
        candidates.erase(candidates.begin() + pick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1145, effect_1145_both_all_stats_up)
SKILL_EFFECT(912, effect_912_drop_gate_zero_pp)
