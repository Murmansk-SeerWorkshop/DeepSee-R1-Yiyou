#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
void j105_zero_random_pp_slots(BattleContext* ctx, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return;
    }
    constexpr int kN = 5;    
    int slots[kN] = {0, 1, 2, 3, 4};
    for (int i = kN - 1; i > 0; --i) {
        std::swap(slots[i], slots[choose_skill_range(*ctx, 1495, 1, actor, target, 0, i)]);
    }
    for (int k = 0; k < want && k < kN; ++k) {
        (void)g_core->pp_zero_slot(ctx, target, slots[k], actor);
    }
}

 
 
EffectResult effect_629_cleanse_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 629, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 629, args,
                     "629 布局=[owner,target,状态码,先制]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kind = args.int_args[2];
    const int prio = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     629, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(kind == 0 || kind == 1, 629, args, "需要 param_type 10");
    EFFECT_ARG_GUARD(prio > 0, 629, args, "需要 先制 > 0");
    const int cleared = kind == 0 ? g_core->clear_stat_boosts_as(ctx, opp, owner)
                                  : g_core->clear_stat_drops(ctx, owner);
    if (cleared <= 0) return EffectResult::kOk;
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 629,
                                 1, {owner, prio},
                                [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                                    if (!c || !a.int_args || a.int_count < 2) {
                                        return EffectResult::kOk;
                                    }
                                    c->ws.preemptive_level[a.int_args[0]] += a.int_args[1];
                                    return EffectResult::kOk;
                                });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1495_reversal_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1495, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1495, args,
                     "1495 布局=[owner,target,概率,槽数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int slots = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1495, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && slots > 0, 1495, args, "需要 概率/槽数 > 0");
    if (!g_core || !g_core->stat_boost_reversal || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    if (g_core->stat_boost_reversal(ctx, opp) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*ctx, 1495, 0, owner, opp, chance)) {
        j105_zero_random_pp_slots(ctx, opp, slots, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(629, effect_629_cleanse_prio)
SKILL_EFFECT(1495, effect_1495_reversal_pp_zero)
