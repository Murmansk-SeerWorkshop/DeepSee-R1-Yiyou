 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <memory>
#include <vector>

namespace {

 
inline void register_once_this_round(BattleContext* ctx, State trigger, int owner,
                                     int effect_id, std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || !fn) {
        return;
    }
    Effect e(effect_id, 0, owner,  1, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner,  1,
                                                 ctx->roundCount);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
}

 
 
 
inline void register_threshold_bridge(BattleContext* ctx, int owner, int effect_id,
                                      std::vector<int> ints, EffectFn fn) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_once_this_round(ctx, st, owner, effect_id, ints, fn);
    }
}

 
 
 
 
inline bool bridge_gate(BattleContext* ctx, const EffectArgs& args, int& owner, int& target,
                        int& threshold) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return false;
    }
    owner = args.int_args[0];
    target = args.int_args[1];
    threshold = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || threshold <= 0) {
        return false;
    }
    return ctx->resolvedDamage.attackerId == owner;
}

 
 
EffectResult threshold_anomaly_tick(BattleContext* ctx, const EffectArgs& args,
                                    bool want_higher) {
    int owner = 0;
    int target = 0;
    int threshold = 0;
    if (!bridge_gate(ctx, args, owner, target, threshold)) {
        return EffectResult::kOk;
    }
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (!g_core || !g_core->apply_anomaly_checked
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    const int final_damage = ctx->resolvedDamage.final;
    if (want_higher ? (final_damage <= threshold) : (final_damage >= threshold)) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

EffectResult effect_1106_bridge_tick(BattleContext* ctx, const EffectArgs& args) {
    return threshold_anomaly_tick(ctx, args,  true);
}

EffectResult effect_594_bridge_tick(BattleContext* ctx, const EffectArgs& args) {
    return threshold_anomaly_tick(ctx, args,  false);
}

 
EffectResult effect_1066_bridge_tick(BattleContext* ctx, const EffectArgs& args) {
    int owner = 0;
    int target = 0;
    int threshold = 0;
    if (!bridge_gate(ctx, args, owner, target, threshold)) {
        return EffectResult::kOk;
    }
    const int fixed = args.int_args[3];
    const int first_bonus = args.int_args[4];
    if (!g_core || !g_core->deal_pink_damage || fixed <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
     
    const int amount = acting_side_is_first(ctx) ? fixed + first_bonus : fixed;
    if (amount > 0) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1106_high_damage_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1106, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 5, 1106, args,
                     "1106 布局=[owner,target,threshold,chance,anomaly]（int_count>=5）");
     
    register_threshold_bridge(ctx, args.int_args[0], 1106,
                              {args.int_args[0], args.int_args[1], args.int_args[2],
                               args.int_args[3], args.int_args[4]},
                              &effect_1106_bridge_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1066_low_damage_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1066, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 5, 1066, args,
                     "1066 布局=[owner,target,threshold,fixed,first_bonus]（int_count>=5）");
    register_threshold_bridge(ctx, args.int_args[0], 1066,
                              {args.int_args[0], args.int_args[1], args.int_args[2],
                               args.int_args[3], args.int_args[4]},
                              &effect_1066_bridge_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_594_low_damage_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 594, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 5, 594, args,
                     "594 布局=[owner,target,threshold,chance,anomaly]（int_count>=5）");
    register_threshold_bridge(ctx, args.int_args[0], 594,
                              {args.int_args[0], args.int_args[1], args.int_args[2],
                               args.int_args[3], args.int_args[4]},
                              &effect_594_bridge_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1106, effect_1106_high_damage_anomaly);
SKILL_EFFECT(1066, effect_1066_low_damage_fixed);
SKILL_EFFECT(594, effect_594_low_damage_anomaly);
