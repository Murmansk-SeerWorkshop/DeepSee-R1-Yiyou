 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_958_anom_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 958, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 958, args,
                     "958 布局=[owner,target,状态码,先制]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    const int prio = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     958, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(code), 958, args,
                     "需要 状态码 ∈ [0,43]");
    EFFECT_ARG_GUARD(prio > 0, 958, args, "需要 先制 > 0");
    if (!g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    if (!g_core->has_active_anomaly(ctx, opp, code)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += prio;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1174_self_boost_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1174, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1174, args,
                     "1174 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1174, args, "需要 owner ∈ {0,1}");
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[self][i] > 0) {
            ctx->ws.preemptive_level[self] += 2;    
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1081_opp_boost_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1081, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1081, args,
                     "1081 布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    const int opp = 1 - self;
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1081, args, "需要 owner ∈ {0,1}");
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            ctx->ws.preemptive_level[self] += 1;    
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_975_roll_power_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 975, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 975, args,
                     "975 布局=[owner,target,概率,倍数,先制]");
    const int self = args.int_args[0];
    const int chance = args.int_args[2];
    const int mult = args.int_args[3];
    const int prio = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     975, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && mult > 1 && prio > 0, 975, args,
                     "需要 概率/先制 > 0 且 倍数 > 1");
    if (roll_skill_percent(*ctx, 975, 0, self, args.int_args[1], chance)) {
        const int view = ctx->ws.skill_power_view[self];
        if (view > 0) {
            ctx->ws.skill_power_view[self] = view * mult;    
        }
        return EffectResult::kOk;
    }
     
     
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 975,
                                 1, {self, 1 - self, prio},
                                &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(958, effect_958_anom_prio)
SKILL_EFFECT(975, effect_975_roll_power_prio)
SKILL_EFFECT(1081, effect_1081_opp_boost_prio)
SKILL_EFFECT(1174, effect_1174_self_boost_prio)
