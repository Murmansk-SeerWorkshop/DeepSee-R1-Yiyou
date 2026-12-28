 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "damage_conversion.h"
#include "ade_fa7053b3_heal.h"
#include "ade_d43d5761_carrier.h"

#include <memory>

namespace {

 
 
constexpr int kSemanticToEngineSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
 
inline bool anomaly_landed(ApplyAnomalyResult r) {
    switch (r) {
        case ApplyAnomalyResult::SUCCESS:
        case ApplyAnomalyResult::REPLACED_EXISTING:
        case ApplyAnomalyResult::DURATION_EXTENDED:
        case ApplyAnomalyResult::CONVERTED:
            return true;
        default:
            return false;
    }
}

 
inline ApplyAnomalyResult checked_apply(BattleContext* ctx, int target, int anomaly,
                                        int actor, int chance) {
    return g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                         actor, chance, ChanceSource::Skill);
}

 
 
 
EffectResult effect_1234_break_then_all_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1234, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1234, args,
                     "1234 布局=[owner,target,N]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int n = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && n > 0, 1234, args,
                     "需要双方侧位合法且 N>0");
    if (!g_core || !g_core->break_round_effects || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        (void)g_core->stat_drop(ctx, opp, slot, n, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_856_break_then_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 856, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 856, args,
                     "856 布局=[owner,target,denom]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && denom > 0, 856, args,
                     "需要双方侧位合法且 denom>0");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);    
    return EffectResult::kOk;
}

 
EffectResult effect_973_break_then_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 973, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 973, args,
                     "973 布局=[owner,target,概率,异常码]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 973, args,
                     "需要双方侧位合法");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 973, args, "需要 0 ≤ 概率 ≤ 100");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 973, args, "异常码非法");
    if (!g_core || !g_core->break_round_effects || chance <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    (void)checked_apply(ctx, opp, anomaly, owner, chance);
    return EffectResult::kOk;
}

 
EffectResult effect_1332_break_then_random_anomalies(BattleContext* ctx,
                                                     const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1332, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1332, args,
                     "1332 布局=[owner,target,种数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && kinds > 0, 1332, args,
                     "需要双方侧位合法且种数>0");
    if (!g_core || !g_core->break_round_effects || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    (void)g_core->attach_random_anomalies(ctx, opp, anomaly_pool_all(), kinds,
                                           100, owner, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1343_break_then_damage_to_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1343, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1343, args,
                     "1343 布局=[owner,target,次数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && times > 0, 1343, args,
                     "需要双方侧位合法且次数>0");
    if (!g_core || !g_core->break_round_effects || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    damage_conversion::install(ctx, owner, ctx->roundCount, 0, 1343180, times);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1370_break_then_anomaly_or_heal_block(BattleContext* ctx,
                                                          const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1370, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1370, args,
                     "1370 布局=[owner,target,异常码,封回血回合]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int rounds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && rounds > 0, 1370, args,
                     "需要双方侧位合法且回合>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1370, args, "异常码非法");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) return EffectResult::kOk;
    if (anomaly_triggered(checked_apply(ctx, opp, anomaly, owner, 100))) {
        return EffectResult::kOk;    
    }
     
    skill_heal::block(ctx, owner, 1370, rounds, 0);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1381_break_then_anomaly_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1381, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1381, args,
                     "1381 布局=[owner,target,回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && rounds > 0, 1381, args,
                     "需要双方侧位合法且回合>0");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
     
    const int epoch = ctx->round_effect_valid_id[owner];
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         rounds,  1381,
                         false, EffectScope::ON_STAGE,
                         0,  1381,
                         ImmunityTier::Modern,
                        [owner, epoch](const BattleContext* c, int) {
                            return c->round_effect_valid_id[owner] == epoch;
                        });
    ctx->rule_center_.grant_reflect(owner,  -1,  1381,
                                     owner, rounds, EffectScope::ON_STAGE, 0,
                                    ctx->round_effect_start_round(owner, rounds));
    return EffectResult::kOk;
}

 
EffectResult effect_1423_break_then_anomaly_or_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1423, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1423, args,
                     "1423 布局=[owner,target,概率,异常码,denom]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && denom > 0, 1423, args,
                     "需要双方侧位合法且 denom>0");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1423, args, "需要 0 ≤ 概率 ≤ 100");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1423, args, "异常码非法");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) return EffectResult::kOk;
    if (chance == 0 || !anomaly_triggered(checked_apply(ctx, opp, anomaly, owner, chance))) {
        (void)heal_max_hp_fraction(ctx, owner, denom);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1523_break_then_drain_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1523, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1523, args,
                     "1523 布局=[owner,target,点数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && amount > 0, 1523, args,
                     "需要双方侧位合法且点数>0");
    if (!g_core || !g_core->break_round_effects || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp_amount(ctx, owner, opp, amount);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1817_break_then_guaranteed_first(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1817, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1817, args,
                     "1817 布局=[owner,target]（int_count>=2）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1817, args,
                     "需要双方侧位合法");
    if (!g_core || !g_core->break_round_effects || !g_core->grant_guaranteed_first) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    g_core->grant_guaranteed_first(ctx, owner,  1);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1190_break_then_mask_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1190, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 1190, args,
                     "1190 布局=[owner,target,攻,防,特攻,特防,速,命中]（int_count>=8）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1190, args,
                     "需要双方侧位合法");
    if (!g_core || !g_core->break_round_effects || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    for (int i = 0; i < 6; ++i) {
        const int levels = args.int_args[2 + i];
        if (levels < 0) {
            (void)g_core->stat_drop(ctx, opp, kSemanticToEngineSlot[i], -levels, owner);
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2195_break_then_priority_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2195, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2195, args,
                     "2195 布局=[owner,target,回合,先制降]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && rounds > 0 && down > 0,
                     2195, args, "需要双方侧位合法且回合/降幅>0");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT,  opp, 2195,
                                rounds, {opp, opp, -down}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2299_break_then_pp_zero_attack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2299, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2299, args,
                     "2299 布局=[owner,target]（int_count>=2）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 2299, args,
                     "需要双方侧位合法");
    if (!g_core || !g_core->break_round_effects || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    const auto& skills = ctx->getPet(opp).skills;
    for (std::size_t i = 0; i < skills.size(); ++i) {
        if (skills[i].type != SkillType::Attribute && skills[i].pp > 0) {
            (void)g_core->pp_zero_slot(ctx, opp, static_cast<int>(i), owner);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_2390_break_then_attack_fullnull(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2390, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2390, args,
                     "2390 布局=[owner,target,回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && rounds > 0, 2390, args,
                     "需要双方侧位合法且回合>0");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    (void)ctx->rule_center_.grant_attack_nullify(
         owner,  2390,  opp,
        rounds, ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds),
        EffectScope::ON_STAGE);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2034_break_then_anomaly_or_mitigate(BattleContext* ctx,
                                                        const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2034, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2034, args,
                     "2034 布局=[owner,target,概率,异常码,回合,减伤%]（int_count>=6）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && rounds > 0, 2034, args,
                     "需要双方侧位合法且回合>0");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100 && pct > 0 && pct < 100, 2034, args,
                     "需要 0 ≤ 概率 ≤ 100 且 0 < 减伤 < 100");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2034, args, "异常码非法");
    if (!g_core || !g_core->break_round_effects) return EffectResult::kOk;
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) return EffectResult::kOk;
    if (chance > 0) {
        const ApplyAnomalyResult r = checked_apply(ctx, opp, anomaly, owner, chance);
        if (anomaly_triggered(r)) return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(owner, rounds);
    const int epoch = ctx->round_effect_valid_id[owner];
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 2034, rounds, {owner},
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, pct, start, rounds, epoch](BattleContext* c, int) {
            if (c->roundCount < start || c->roundCount >= start+rounds ||
                c->round_effect_valid_id[owner] != epoch || c->resolvedDamage.defenderId != owner) return;
            c->resolvedDamage.reduce_general(pct);
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2038_break_branch_self_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2038, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2038, args,
                     "2038 布局=[owner,target,对手异常,自身异常,到期恢复异常]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int a_opp = args.int_args[2];
    const int a_self = args.int_args[3];
    const int a_heal = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 2038, args,
                     "需要双方侧位合法");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(a_opp) && is_valid_abnormal_status_id(a_self)
                         && is_valid_abnormal_status_id(a_heal), 2038, args, "异常码非法");
    if (!g_core || !g_core->break_round_effects || !g_core->apply_anomaly
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const BreakResult br = g_core->break_round_effects(ctx, opp);
    if (br == BreakResult::SUCCESS) {
        g_core->apply_anomaly(ctx, opp, a_opp, random_anomaly_duration(), owner);
        return EffectResult::kOk;
    }
    if (br != BreakResult::NO_EFFECTS) {
        return EffectResult::kOk;    
    }
    if (!anomaly_landed(g_core->apply_anomaly(ctx, owner, a_self,
                                              random_anomaly_duration(), owner))) {
        return EffectResult::kOk;    
    }
    const int r0 = ctx->roundCount;
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_EXPIRED, owner, r0,  9,
         true,
        [owner, a_heal](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.amount != a_heal || !g_core
                || !g_core->heal_amount) {
                return;
            }
            (void)g_core->heal_amount(c, owner, max_hp_of(c, owner));    
        },
        WatcherScope::TEAM);    
    return EffectResult::kOk;
}

 
 
EffectResult effect_2438_break_then_double_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2438, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 7, 2438, args,
                     "2438 布局=[owner,target,概率1,异常1,概率2,异常2,低体%]（int_count>=7）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int c0 = args.int_args[2];
    const int a0 = args.int_args[3];
    const int c1 = args.int_args[4];
    const int a1 = args.int_args[5];
    const int hpp = args.int_args[6];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 2438, args,
                     "需要双方侧位合法");
    EFFECT_ARG_GUARD(c0 >= 0 && c0 <= 100 && c1 >= 0 && c1 <= 100 && hpp > 0 && hpp <= 100,
                     2438, args, "需要概率 ∈ [0,100] 且 0 < 低体% ≤ 100");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(a0) && is_valid_abnormal_status_id(a1), 2438,
                     args, "异常码非法");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const bool low_hp = ctx->getPet(owner).hp * 100 < max_hp_of(ctx, owner) * hpp;
    if (!low_hp
        && g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    if (c0 > 0) {
        (void)checked_apply(ctx, opp, a0, owner, c0);
    }
    if (c1 > 0) {
        (void)checked_apply(ctx, opp, a1, owner, c1);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2452_break_then_anomaly_or_all_down(BattleContext* ctx,
                                                        const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2452, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2452, args,
                     "2452 布局=[owner,target,异常码,全属性降]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && down > 0, 2452, args,
                     "需要双方侧位合法且降幅>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2452, args, "异常码非法");
    if (!g_core || !g_core->break_round_effects || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) return EffectResult::kOk;
    if (anomaly_triggered(checked_apply(ctx, opp, anomaly, owner, 100))) {
        return EffectResult::kOk;    
    }
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        (void)g_core->stat_drop(ctx, opp, slot, down, owner);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2557_break_then_triple_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2557, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2557, args,
                     "2557 布局=[owner,target,异常1,异常2,异常3]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 2557, args,
                     "需要双方侧位合法");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[2])
                         && is_valid_abnormal_status_id(args.int_args[3])
                         && is_valid_abnormal_status_id(args.int_args[4]), 2557, args,
                     "异常码非法");
    if (!g_core || !g_core->break_round_effects || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    for (int i = 2; i <= 4; ++i) {
        g_core->apply_anomaly(ctx, opp, args.int_args[i], random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(856, effect_856_break_then_heal)
SKILL_EFFECT(973, effect_973_break_then_chance_anomaly)
SKILL_EFFECT(1190, effect_1190_break_then_mask_down)
SKILL_EFFECT(1234, effect_1234_break_then_all_down)
SKILL_EFFECT(1332, effect_1332_break_then_random_anomalies)
SKILL_EFFECT(1343, effect_1343_break_then_damage_to_heal)
SKILL_EFFECT(1370, effect_1370_break_then_anomaly_or_heal_block)
SKILL_EFFECT(1381, effect_1381_break_then_anomaly_reflect)
SKILL_EFFECT(1423, effect_1423_break_then_anomaly_or_heal)
SKILL_EFFECT(1523, effect_1523_break_then_drain_fixed)
SKILL_EFFECT(1817, effect_1817_break_then_guaranteed_first)
SKILL_EFFECT(2034, effect_2034_break_then_anomaly_or_mitigate)
SKILL_EFFECT(2038, effect_2038_break_branch_self_anomaly)
SKILL_EFFECT(2195, effect_2195_break_then_priority_down)
SKILL_EFFECT(2299, effect_2299_break_then_pp_zero_attack)
SKILL_EFFECT(2390, effect_2390_break_then_attack_fullnull)
SKILL_EFFECT(2438, effect_2438_break_then_double_anomaly)
SKILL_EFFECT(2452, effect_2452_break_then_anomaly_or_all_down)
SKILL_EFFECT(2557, effect_2557_break_then_triple_anomaly)
