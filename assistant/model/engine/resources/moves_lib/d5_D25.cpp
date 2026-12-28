#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../ade_461c430c_hope.h"
#include "../ade_461c430c_common.h"

#include "../curse_stack.h"

namespace {

constexpr int kLiumengMarkId = 2386;              
constexpr int kLiumengHopeSlotKey = 238691;       
constexpr int k2305OnceKey = 990230510;       

int storage_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
EffectResult effect_2305_once_flower_or_curse(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (storage_int(ctx, k2305OnceKey) != 0) {
        return EffectResult::kOk;    
    }
     
    const int lm_slot = [&]() -> int {
        for (int slot = 0; slot < 6; ++slot) {
            const ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
            if (pet.soulMark.id == kLiumengMarkId) {
                return slot;
            }
        }
        return -1;
    }();
    if (lm_slot < 0) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->seerRobot[owner].elfPets[lm_slot].soulmark_storage;
    if (const auto it = storage.find(hope17::matured); it != storage.end()) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k2305OnceKey] = 1;
    if (storage.count(kLiumengHopeSlotKey)) {
         
        storage[hope17::danger] = any_int_or(storage[hope17::danger]) + 1;
        ctx->getPet(owner).hp = 0;
        g_core->defeat_pet(ctx, owner, ctx->on_stage[owner], owner, DefeatCause::HP_CONSUME);
        return EffectResult::kOk;
    }
     
    ensure_curse_wiring(ctx, g_core);
    add_curse_stacks_slot(ctx, owner, lm_slot,  10);
    return EffectResult::kOk;
}

 
EffectResult effect_1756_break_sleep_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int seal_count = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
     
    const auto broken=g_core->break_round_effects(ctx,target);
    if (broken==BreakResult::NO_EFFECTS) return EffectResult::kOk;
    if (broken==BreakResult::SUCCESS) {
        auto r=g_core->apply_anomaly_checked(ctx,target,status,random_anomaly_duration(),
                                              owner,chance,ChanceSource::Skill);
        if (anomaly_triggered(r)) return EffectResult::kOk;
    }
     
    if (g_core->seal_skill) {
        g_core->seal_skill(ctx,  owner,  target,  1756,
                            true,  false,  seal_count,
                            0,  true,
                            -1, EffectScope::ON_STAGE,
                            false,  100,
                            false);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_805_clear_then_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts
        || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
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
        const int pick = choose_skill_range(*ctx, 805, 0, owner, target, 0, static_cast<int>(candidates.size()) - 1);
        (void)g_core->pp_zero_slot(ctx, target, candidates[static_cast<std::size_t>(pick)],
                                    owner);
        candidates.erase(candidates.begin() + pick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2305, effect_2305_once_flower_or_curse);
SKILL_EFFECT(1756, effect_1756_break_sleep_seal);
SKILL_EFFECT(805, effect_805_clear_then_pp_zero);
