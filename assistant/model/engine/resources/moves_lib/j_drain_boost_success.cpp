 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"
#include "limited_skill.h"

namespace {

 

 
inline bool drain_succeeded(BattleContext* ctx, int owner, int opp) {
    return g_core && g_core->transfer_stat_boosts
        && g_core->transfer_stat_boosts(ctx,  opp,  owner) > 0;
}

 
inline bool has_no_stat_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return false;
        }
    }
    return true;
}

bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED;
}

 
void all_stats_down(BattleContext* ctx, int owner, int opp, int n) {
    if (!g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, n, owner);
    }
}

void drain_points(BattleContext* ctx, int owner, int opp, int points) {
    (void)absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED);
}

 
EffectResult j4_attack_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[1];
    if (owner < 0 || owner > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
     
     
    if (!used_skill_this_round(ctx, owner) || !selected_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 
EffectResult effect_1159_drain_then_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1159, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1159, args,
                     "1159 布局=[owner,target,免疫次数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1159,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(counts > 0, 1159, args, "需要 免疫次数 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  1159,
                         false, EffectScope::ON_STAGE,
                         counts,  1159);
    return EffectResult::kOk;
}

 
EffectResult effect_1022_drain_then_drain_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1022, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1022, args,
                     "1022 布局=[owner,target,吸取点数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1022,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 1022, args, "需要 吸取点数 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    drain_points(ctx, owner, opp, points);
    return EffectResult::kOk;
}

 
EffectResult effect_1261_drain_then_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1261, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1261, args,
                     "1261 布局=[owner,target,固伤]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1261,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 1261, args, "需要 固伤 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, amount);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1776_drain_then_attack_null(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1776, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1776, args,
                     "1776 布局=[owner,target,回合数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1776,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1776, args, "需要 回合数 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
     
    ctx->rule_center_.grant_attack_nullify(opp, 1776, opp, rounds, ctx->round_effect_start_round(owner, rounds),
                                           EffectScope::ON_STAGE, ctx->round_effect_valid_id[opp]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1726_drain_then_prio_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1726, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1726, args,
                     "1726 布局=[owner,target,回合,先制降幅,全属性降幅]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int prio_down = args.int_args[3];
    const int all_down = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1726,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && prio_down > 0 && all_down > 0, 1726, args,
                     "需要 回合/降幅 均 > 0");
     
    if (has_no_stat_boost(ctx, opp)) {
        all_stats_down(ctx, owner, opp, all_down);
        return EffectResult::kOk;
    }
    if (!drain_succeeded(ctx, owner, opp)) return EffectResult::kOk;
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, opp, 1726, rounds,
                                {opp, owner, -prio_down}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
EffectResult effect_1542_drain_then_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1542, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1542, args,
                     "1542 布局=[owner,target,异常码,全属性降幅]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int all_down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1542,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly) && all_down > 0, 1542, args,
                     "需要 异常码 ∈ [0,43] 且 降幅 > 0");
     
    if (has_no_stat_boost(ctx, opp)) {
        all_stats_down(ctx, owner, opp, all_down);
    } else if (drain_succeeded(ctx, owner, opp) && g_core && g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                            owner, 100, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1354_drain_then_drain_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1354, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1354, args,
                     "1354 布局=[owner,target,吸取点数,全属性降幅]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    const int all_down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1354,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0 && all_down > 0, 1354, args, "需要 点数/降幅 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    drain_points(ctx, owner, opp, points);
    if (has_no_stat_boost(ctx, opp)) {
        all_stats_down(ctx, owner, opp, all_down);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1681_drain_then_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1681, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1681, args,
                     "1681 布局=[owner,target,次数,减伤点数]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    const int flat = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1681,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(times > 0 && flat > 0, 1681, args, "需要 次数/点数 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    auto remaining = std::make_shared<int>(times);
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [owner, flat, remaining](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || *remaining <= 0) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            --*remaining;    
            d.final = std::max(0, d.final - flat);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1310_drain_then_first(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1310, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1310, args,
                     "1310 布局=[owner,target,回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1310,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1310, args, "需要 回合 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1310, rounds,
                                {owner, 1 - owner,  9}, &effect_set_guaranteed_first);
    return EffectResult::kOk;
}

 
 
constexpr int kNode2444Prio = 990244401;

EffectResult effect_2444_drain_then_seal_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2444, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2444, args,
                     "2444 布局=[owner,target,封属回合,先制回合,先制加成]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int seal_rounds = args.int_args[2];
    const int prio_rounds = args.int_args[3];
    const int prio_bonus = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2444,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(seal_rounds > 0 && prio_rounds > 0 && prio_bonus > 0, 2444, args,
                     "需要 三参数 > 0");
     
    if (drain_succeeded(ctx, owner, opp) && g_core && g_core->seal_skill) {
        (void)g_core->seal_skill(ctx,  owner,  opp,  2444,
                                  true,  false,  1,
                                  seal_rounds,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
    }
     
    if (has_no_stat_boost(ctx, opp)) {
        register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, kNode2444Prio,
                                    prio_rounds, {owner, prio_bonus},
                                    &j4_attack_priority_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2385_drain_immune_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2385, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2385, args,
                     "2385 布局=[owner,target,免疫次数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2385,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(counts > 0, 2385, args, "需要 免疫次数 > 0");
     
    if (has_no_stat_boost(ctx, opp)) {
        g_core->break_round_effects(ctx, opp);
        return EffectResult::kOk;
    }
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  2385,
                         false, EffectScope::ON_STAGE,
                         counts,  2385);
    return EffectResult::kOk;
}

 
EffectResult effect_2361_drain_then_self_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2361, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2361, args,
                     "2361 布局=[owner,target,自身异常码]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2361,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2361, args,
                     "需要 异常码 ∈ [0,43]");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(ctx, owner, anomaly, random_anomaly_duration(),
                                            owner,  100, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2047_drain_then_attr_hit_invalid(BattleContext* ctx,
                                                     const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2047, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2047, args,
                     "2047 布局=[owner,target,回合数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2047,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 2047, args, "需要 回合数 > 0");
    if (!drain_succeeded(ctx, owner, opp)) {
        return EffectResult::kOk;
    }
    ctx->grant_skill_invalid(owner, opp, -1, 2047, SealKind::SEAL_ATTRIBUTE_HIT, 0, rounds, false);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1159, effect_1159_drain_then_immune)
SKILL_EFFECT(1022, effect_1022_drain_then_drain_hp)
SKILL_EFFECT(1261, effect_1261_drain_then_fixed)
SKILL_EFFECT(1776, effect_1776_drain_then_attack_null)
SKILL_EFFECT(1726, effect_1726_drain_then_prio_down)
SKILL_EFFECT(1542, effect_1542_drain_then_anomaly)
SKILL_EFFECT(1354, effect_1354_drain_then_drain_down)
SKILL_EFFECT(1681, effect_1681_drain_then_reduce)
SKILL_EFFECT(1310, effect_1310_drain_then_first)
SKILL_EFFECT(2444, effect_2444_drain_then_seal_prio)
SKILL_EFFECT(2385, effect_2385_drain_immune_break)
SKILL_EFFECT(2361, effect_2361_drain_then_self_anomaly)
SKILL_EFFECT(2047, effect_2047_drain_then_attr_hit_invalid)
