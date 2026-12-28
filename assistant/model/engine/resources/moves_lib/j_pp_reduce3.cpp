#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

namespace {

constexpr int k2033AuditBase = 202033100;    
constexpr int k2081AuditBase = 202081100;    
constexpr int k1621AuditBase = 201621100;    

 
bool j252_not_defeated(BattleContext* ctx, int target) {
    return ctx && target >= 0 && target <= 1 && ctx->getPet(target).hp > 0;
}

 
bool j252_foe_statused(BattleContext* ctx, int target) {
    if (!ctx || !g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            return true;
        }
    }
    return false;
}

 
 
int j252_zero_random_pp_slots(BattleContext* ctx, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return 0;
    }
    ElfPet& pet = ctx->getPet(target);
    std::vector<ChanceOption> candidates;
    for (int i = 0; i < static_cast<int>(pet.skills.size()); ++i) {
        if (pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back({i, 1});
        }
    }
    const int n = std::min(want, static_cast<int>(candidates.size()));
    int zeroed = 0;
    for (int i = 0; i < n; ++i) {
        const auto remaining = std::span<const ChanceOption>(candidates).subspan(i);
        const int slot = choose_skill_slot(*ctx, 2081, 0, actor, target, remaining);
        const auto first = candidates.begin() + i;
        std::iter_swap(first, std::find(first, candidates.end(), ChanceOption{slot, 1}));
        const int before = pet.skills[static_cast<std::size_t>(slot)].pp;
        (void)g_core->pp_zero_slot(ctx, target, slot, actor);
        if (before > 0 && pet.skills[static_cast<std::size_t>(slot)].pp == 0) {
            ++zeroed;
        }
    }
    return zeroed;
}

 
void j252_register_after_action(BattleContext* ctx, int owner, int effect_id,
                                std::vector<int> payload, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, effect_id,  1, payload, fn);
    }
}

 
EffectResult j252_2033_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int points = args.int_args[2];
    if (!j252_not_defeated(ctx, target)) {
        ctx->plugin_storage[k2033AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    if (points > 0 && g_core && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, target, points);
        ctx->plugin_storage[k2033AuditBase + owner] = 1;
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2033_not_defeat_pp_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2033, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2033, args,
                     "2033 布局=[owner,target,点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2033, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 2033, args, "需要 点数 > 0");
    j252_register_after_action(ctx, owner, 2033, {owner, target, points}, &j252_2033_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2081_no_anomaly_random_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2081, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2081, args,
                     "2081 布局=[owner,target,槽数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slots = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2081, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(slots > 0, 2081, args, "需要 槽数 > 0");
    if (j252_foe_statused(ctx, target)) {
        ctx->plugin_storage[k2081AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    const int zeroed = j252_zero_random_pp_slots(ctx, target, slots, owner);
    ctx->plugin_storage[k2081AuditBase + owner] = 1000 + zeroed;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1621_chance_pp_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1621, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1621, args,
                     "1621 布局=[owner,target,概率,点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1621, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 1621, args, "需要 点数 > 0");

    const bool full_hp = ctx->getPet(owner).hp >= max_hp_of(ctx, owner);
    const int effective_pct = full_hp ? std::min(100, pct * 2) : pct;    
    const int effective_points = full_hp ? points * 2 : points;
    const bool hit = roll_skill_percent(*ctx, 1621, 0, owner, target, effective_pct);
    ctx->plugin_storage[k1621AuditBase + owner * 2] = (hit ? 1000 : 0) + effective_pct;
    ctx->plugin_storage[k1621AuditBase + owner * 2 + 1] = effective_points;
    if (hit && g_core && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, target, effective_points);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2033, effect_2033_not_defeat_pp_reduce)
SKILL_EFFECT(2081, effect_2081_no_anomaly_random_zero)
SKILL_EFFECT(1621, effect_1621_chance_pp_reduce)
