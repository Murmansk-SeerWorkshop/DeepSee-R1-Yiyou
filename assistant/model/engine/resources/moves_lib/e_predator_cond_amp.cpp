 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <algorithm>

namespace {

 
bool opponent_has_any_boost(const BattleContext* ctx, int opp) {
    if (!ctx || opp < 0 || opp > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            return true;
        }
    }
    return false;
}

 
EffectResult effect_428_predator_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 428, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 428, args, "需要 [owner,target,n]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int n = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 428, args,
                     "owner/target 越界");
    if (n <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    if (!is_predator(ctx, owner)) {
        return EffectResult::kOk;    
    }
    (void)g_core->deal_pink_damage(ctx, target, n, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
EffectResult effect_188_anomaly_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 188, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 2, 188, args, "需要 [owner,target]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 188, args,
                     "owner/target 越界");
    if (!ctx->has_any_active_abnormal_status(opp)) {
        return EffectResult::kOk;
    }
     
    const int defense = ctx->ws.skill_type_view[owner] == int(SkillType::Special) ? 3 : 2;
    if (!ctx->crit_happened[owner] && ctx->ability_level(opp, defense) > 0
        && !ctx->is_immune(opp, ImmunityType::STAT_CLEAR, ctx->currentState)) {
        auto when = acting_side_is_first(ctx) ? State::BATTLE_FIRST_AFTER_ACTION
                                               : State::BATTLE_SECOND_AFTER_ACTION;
        register_round_effect(ctx, when, owner, 188, 1, {owner, opp, defense, ctx->on_stage[opp]},
            [](BattleContext* b, const EffectArgs& a) {
                const int t = a.int_args[1], stat = a.int_args[2];
                if (b->on_stage[t] == a.int_args[3] && b->ability_level(t, stat) > 0)
                    g_core->stat_change(b, t, stat, -b->ability_level(t, stat));
                return EffectResult::kOk;
            });
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1020_all_up_cond_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1020, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1020, args, "需要 [owner,target,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int n = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1020, args,
                     "owner/target 越界");
    if (n <= 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, opponent_has_any_boost(ctx, opp) ? n : n * 2);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(428, effect_428_predator_fixed);
SKILL_EFFECT(188, effect_188_anomaly_power_double);
SKILL_EFFECT(1020, effect_1020_all_up_cond_double);
