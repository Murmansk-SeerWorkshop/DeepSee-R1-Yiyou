 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
EffectResult effect_985_seal_grant_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 985, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 985, args,
                     "需要 [owner, target, rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner
                         && rounds > 0, 985, args, "需要 owner/target ∈ {0,1} 且 rounds > 0");
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
     
    g_core->seal_skill(ctx,  owner,  opp,  985,
                        true,  false,  0,
                        rounds,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
EffectResult effect_985_drain_boosts_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 985, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 985, args,
                     "需要 [owner, target, rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner
                         && rounds > 0, 985, args, "需要 owner/target ∈ {0,1} 且 rounds > 0");
    if (!g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
     
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 985,
                                 1, {owner, opp, rounds},
                                &effect_985_seal_grant_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1062_drain_boosts_drain_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1062, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1062, args,
                     "需要 [owner, target, denom]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner
                         && denom > 0, 1062, args, "需要 owner/target ∈ {0,1} 且 denom > 0");
    if (!g_core || !g_core->transfer_stat_boosts || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
     
    (void)g_core->drain_hp(ctx,  owner,  opp, denom);
    return EffectResult::kOk;
}

 
EffectResult effect_1214_anomaly_gate_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1214, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1214, args,
                     "需要 [owner, target, amount]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner
                         && amount > 0, 1214, args, "需要 owner/target ∈ {0,1} 且 amount > 0");
    if (!g_core || !g_core->has_active_anomaly || !g_core->deal_pink_damage
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    bool foe_abnormal = false;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, opp, id)) {
            foe_abnormal = true;
            break;
        }
    }
    if (!foe_abnormal) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp_amount(ctx, owner, opp, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(985, effect_985_drain_boosts_seal_attribute)
SKILL_EFFECT(1062, effect_1062_drain_boosts_drain_hp)
SKILL_EFFECT(1214, effect_1214_anomaly_gate_drain)
