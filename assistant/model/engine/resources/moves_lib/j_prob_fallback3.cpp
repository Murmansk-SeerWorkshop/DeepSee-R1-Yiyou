 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int kJ14Node1024Fallback = 990102401;
constexpr int kAudit1274Base = 990127410;    

 
bool j14_try_main(BattleContext* ctx, int owner, int target, int chance, int anomaly) {
    if (!g_core || !g_core->apply_anomaly_checked || chance <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return false;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    return anomaly_triggered(r);
}

 
bool has_any_stat_drop(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult j14_1024_fallback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int taken_at_roll = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int taken = ctx->ws.round_taken_attack_damage[owner] - taken_at_roll;
    if (taken <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, taken * pct / 100, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
void j14_1024_roll_round(BattleContext* ctx, int owner, int opp, int chance, int pct, int subsite) {
    if (!ctx || owner < 0 || owner > 1 || opp < 0 || opp > 1 || chance <= 0 || pct <= 0) {
        return;
    }
    if (roll_skill_percent(*ctx, 1024, subsite, owner, owner, chance)) {
        ctx->rule_center_.grant_immune(
            owner, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
             1, ctx->roundCount,  0,  false,
            EffectScope::ON_STAGE,  -1,  0,
             1024);
        return;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, owner, kJ14Node1024Fallback,
                           1, {owner, opp, pct, ctx->ws.round_taken_attack_damage[owner]},
                          &j14_1024_fallback_tick);
}

 
 
 
EffectResult j14_1024_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    j14_1024_roll_round(ctx, args.int_args[0], args.int_args[1], args.int_args[2],
                        args.int_args[3],  1);
    return EffectResult::kOk;
}

}   

 

 
EffectResult effect_966_chance_or_all_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 966, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 966, args,
                     "966 布局=[owner,target,概率,异常,全属性提升]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int up = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 966, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 966, args,
                     "{1} 须为合法异常码");
    EFFECT_ARG_GUARD(up > 0, 966, args, "需要 全属性提升 > 0");
    if (j14_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, up);    
    return EffectResult::kOk;
}

 
EffectResult effect_1274_chance_double_on_drops(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1274, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1274, args,
                     "1274 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1274, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1274, args,
                     "{1} 须为合法异常码");
    EFFECT_ARG_GUARD(chance > 0, 1274, args, "需要 概率 > 0");
     
    const int eff = has_any_stat_drop(ctx, target) ? std::min(2 * chance, 100) : chance;
    ctx->plugin_storage[kAudit1274Base + owner] = eff;    
    (void)j14_try_main(ctx, owner, target, eff, args.int_args[3]);
    return EffectResult::kOk;
}

 
EffectResult effect_1248_anomaly_gate_chance(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1248, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1248, args,
                     "1248 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1248, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1248, args,
                     "{1} 须为合法异常码");
    if (!ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    (void)j14_try_main(ctx, owner, target, args.int_args[2], args.int_args[3]);
    return EffectResult::kOk;
}

 
EffectResult effect_1488_predator_gate_chance(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1488, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1488, args,
                     "1488 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1488, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1488, args,
                     "{1} 须为合法异常码");
    if (!is_predator(ctx, owner)) {
        return EffectResult::kOk;    
    }
    (void)j14_try_main(ctx, owner, target, args.int_args[2], args.int_args[3]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1024_chance_immune_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1024, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1024, args,
                     "1024 布局=[owner,target,回合,概率,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1024, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0 && pct > 0, 1024, args,
                     "需要 回合/概率/pct > 0");
    const bool now = ctx->round_effect_start_round(owner, rounds) == ctx->roundCount;
    if (now) j14_1024_roll_round(ctx, owner, opp, chance, pct,  0);
    const int remaining = rounds - static_cast<int>(now);
    if (remaining > 0) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1024, remaining,
                                    {owner, opp, chance, pct}, &j14_1024_round_tick);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(966, effect_966_chance_or_all_up)
SKILL_EFFECT(1274, effect_1274_chance_double_on_drops)
SKILL_EFFECT(1248, effect_1248_anomaly_gate_chance)
SKILL_EFFECT(1488, effect_1488_predator_gate_chance)
SKILL_EFFECT(1024, effect_1024_chance_immune_window)
