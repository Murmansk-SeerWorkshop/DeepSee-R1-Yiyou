#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace {

constexpr int k1519AuditBase = 990151900;    

 
bool j220_foe_has_drop(const BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
int j220_zero_random_pp_slots(BattleContext* ctx, int subsite, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return 0;
    }
    ElfPet& pet = ctx->getPet(target);
    std::vector<int> candidates;
    for (int i = 0; i < static_cast<int>(pet.skills.size()); ++i) {
        if (pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back(i);
        }
    }
    const int n = std::min(want, static_cast<int>(candidates.size()));
    int zeroed = 0;
    for (int i = 0; i < n; ++i) {
         
        const int j = choose_skill_range(*ctx, 1519, subsite, actor, target, i, static_cast<int>(candidates.size()) - 1);
        std::swap(candidates[static_cast<std::size_t>(i)],
                  candidates[static_cast<std::size_t>(j)]);
        const int slot = candidates[static_cast<std::size_t>(i)];
        const int before = pet.skills[static_cast<std::size_t>(slot)].pp;
        (void)g_core->pp_zero_slot(ctx, target, slot, actor);
        if (before > 0 && pet.skills[static_cast<std::size_t>(slot)].pp == 0) {
            ++zeroed;
        }
    }
    return zeroed;
}

 
 
EffectResult effect_1519_double_branch_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1519, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1519, args,
                     "1519 布局=[owner,target,pct1,slots1,pct2,slots2]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct1 = args.int_args[2];
    const int slots1 = args.int_args[3];
    const int pct2 = args.int_args[4];
    const int slots2 = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1519, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }

    constexpr int kBaseClear = 0;
    constexpr int kClearIfDropped = 1;
    constexpr int kBaseSlot = 2;
    constexpr int kSlotIfDropped = 3;
     
    const bool hit1 = roll_skill_percent(*ctx, 1519, kBaseClear, owner, target, pct1);
    const int zeroed1 = hit1 ? j220_zero_random_pp_slots(ctx, kBaseSlot, target, slots1, owner) : 0;
    ctx->plugin_storage[k1519AuditBase + owner * 2] = (hit1 ? 1000 : 0) + zeroed1;

     
    const bool gate = j220_foe_has_drop(ctx, target);
    int audit2 = -1;
    if (gate) {
        const bool hit2 = roll_skill_percent(*ctx, 1519, kClearIfDropped, owner, target, pct2);
        const int zeroed2 = hit2 ? j220_zero_random_pp_slots(ctx, kSlotIfDropped, target, slots2, owner) : 0;
        audit2 = (hit2 ? 1000 : 0) + zeroed2;
    }
    ctx->plugin_storage[k1519AuditBase + owner * 2 + 1] = audit2;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1519, effect_1519_double_branch_pp_zero)
