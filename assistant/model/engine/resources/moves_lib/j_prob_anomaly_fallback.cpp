#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "use_window.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/ade_fa7053b3_skill_heal.h>

#include <cstdlib>
#include <vector>

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

 
bool j3_try_main(BattleContext* ctx, int owner, int target, int chance, int anomaly) {
    if (!g_core || !g_core->apply_anomaly_checked || chance <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return false;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    return anomaly_triggered(r);
}

 
 
EffectResult j3_1111_amp_extra_tick(BattleContext* ctx, const EffectArgs& args) {
    return effect_set_damage_amp_extra(ctx, args);
}

 
 
EffectResult j3_1390_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod[opp] *= (1.0f - static_cast<float>(pct) / 100.0f);
    return EffectResult::kOk;
}

 
EffectResult j3_2068_break_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
    const int foe = args.int_args[1];
    {
    const skill_heal::Scope scope(ctx, foe);    
    for (auto& [key, effect] : ctx->skills_effects.at(State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, foe)) {
        (void)key;
        if (effect->source_id_ == 2067 && effect->valid_id_ == ctx->round_effect_valid_id[foe]
            && !effect->isExpired(ctx->roundCount)) {
            (*effect)(ctx);
        }
    }
    }
    (void)g_core->break_round_effects(ctx, args.int_args[1]);
    return EffectResult::kOk;
}

 
 
 
void j3_arm_immune_reflect_fixed(BattleContext* ctx, int self, int count, int pct,
                                 DamageKind kind = DamageKind::FIXED) {
    if (!ctx || self < 0 || self > 1 || count <= 0) {
        return;
    }
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, remaining = count, pct, kind](BattleContext* c, int bucket_owner) mutable {
            if (!c || bucket_owner != self || remaining <= 0 || !g_core) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            const int attacker = d.attackerId;
            const int immune_amount = d.final;    
            if (attacker < 0 || attacker > 1) {
                return;
            }
            --remaining;
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
            const int reflect = immune_amount * pct / 100;
            if (reflect > 0 && g_core->deal_pink_damage) {
                g_core->deal_pink_damage(c, attacker, reflect, kind, self);
            }
        });
}

}   

 

 
EffectResult effect_1111_chance_or_amp_extra(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1111, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1111, args,
                     "1111 布局=[owner,target,概率,异常,回合,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int rounds = args.int_args[4];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1111, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1111, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, chance, args.int_args[3])) {
        return EffectResult::kOk;
    }
     
    if (rounds > 0 && pct != 0) {
        std::vector<int> tick_args{owner, target, pct};
        if (ctx->ws.skill_type_view[owner] != int(SkillType::Attribute)) {
            register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1111, rounds,
                                        std::move(tick_args), &j3_1111_amp_extra_tick);
            return EffectResult::kOk;
        }
        effect_set_damage_amp_extra(ctx, EffectArgs(tick_args));
        register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 1111, rounds,
                              std::move(tick_args), &j3_1111_amp_extra_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1231_chance_or_maxhp_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1231, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1231, args,
                     "1231 布局=[owner,target,概率,异常,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1231, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1231, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (denom > 0 && g_core->deal_pink_damage && ctx->getPet(target).hp > 0) {
        g_core->deal_pink_damage(ctx, target, max_hp_of(ctx, target) / denom,
                                 DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1278_chance_or_immune_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1278, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1278, args,
                     "1278 布局=[owner,target,概率,异常,次数]");
    const int owner = args.int_args[0];
    const int count = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1278, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1278, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    j3_arm_immune_reflect_fixed(ctx, owner, count, 100);    
    return EffectResult::kOk;
}

 
 
EffectResult effect_1335_chance_or_stat_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1335, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1335, args,
                     "1335 布局=[owner,target,概率,异常,项数,级数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[4];
    const int levels = std::abs(args.int_args[5]);
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1335, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1335, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, opp, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (count <= 0 || levels <= 0 || !g_core->stat_drop || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    std::vector<ChanceOption> pool;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        pool.push_back({i, 1});
    }
    for (int k = 0; k < count && !pool.empty(); ++k) {
        const int stat = choose_skill_slot(*ctx, 1335, 0, owner, opp, pool);
        pool.erase(std::find(pool.begin(), pool.end(), ChanceOption{stat, 1}));
        g_core->stat_drop(ctx, opp, stat, levels, owner);    
        g_core->stat_change(ctx, owner, stat, levels);       
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1390_chance_or_dodge_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1390, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1390, args,
                     "1390 布局=[owner,target,概率,异常,回合,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[4];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1390, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1390, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, opp, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (rounds > 0 && pct > 0) {
        std::vector<int> tick_args{owner, opp, pct};
        j3_1390_dodge_tick(ctx, EffectArgs(tick_args));    
        register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 1390, rounds,
                              std::move(tick_args), &j3_1390_dodge_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1482_chance_or_steal_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1482, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1482, args,
                     "1482 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1482, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1482, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts) {
        (void)g_core->transfer_stat_boosts(ctx, target, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1660_chance_or_pp_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1660, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1660, args,
                     "1660 布局=[owner,target,概率,异常,点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int points = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1660, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1660, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (points > 0 && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, target, points);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1727_chance_or_immune_reflect_pct(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1727, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1727, args,
                     "1727 布局=[owner,target,概率,异常,次数,pct]");
    const int owner = args.int_args[0];
    const int count = args.int_args[4];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1727, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1727, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    j3_arm_immune_reflect_fixed(ctx, owner, count, pct, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1788_chance_or_selfhp_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1788, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1788, args,
                     "1788 布局=[owner,target,概率,异常,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1788, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1788, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (pct <= 0 || ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;
    }
    const int amount = max_hp_of(ctx, owner) * pct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_immune(target, ImmunityType::PINK_DAMAGE, ctx->currentState)) {
        if (g_core->deal_true_damage) {
            (void)g_core->deal_true_damage(ctx, target, amount, owner);    
        }
        return EffectResult::kOk;
    }
    if (g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1819_chance_or_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1819, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1819, args,
                     "1819 布局=[owner,target,概率,异常,次数]");
    const int owner = args.int_args[0];
    const int counts = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1819, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1819, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (counts > 0) {
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                             0,  1819,  false,
                            EffectScope::ON_STAGE,  counts,
                             1819);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1823_chance_cascade(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1823, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 13, 1823, args,
                     "1823 布局=[owner,target,概率1,异常1,概率2,异常2,对象旗,六槽×6]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1823, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3])
                         && is_valid_abnormal_status_id(args.int_args[5]),
                     1823, args, "{1}/{3} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (j3_try_main(ctx, owner, target, args.int_args[4], args.int_args[5])) {
        return EffectResult::kOk;
    }
     
    const int dst = (args.int_args[6] == 1) ? target : owner;
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[7 + i];
        if (delta == 0) {
            continue;
        }
        const int slot = kStatMap[i];
        if (delta < 0) {
            if (g_core->stat_drop) {
                if (dst == target) {
                    g_core->stat_drop(ctx, dst, slot, -delta, owner);    
                } else {
                    g_core->stat_change(ctx, dst, slot, delta);          
                }
            }
        } else if (g_core->stat_change) {
            g_core->stat_change(ctx, dst, slot, delta);
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1824_chance_or_mark_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1824, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1824, args,
                     "1824 布局=[owner,target,概率,异常,每层次数]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1824, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1824, args,
                     "{1} 须为合法异常码");
    (void)j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3]);
    return EffectResult::kOk;    
}

 
EffectResult effect_1837_chance_or_self_all_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1837, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1837, args,
                     "1837 布局=[owner,target,概率,异常,级数]");
    const int owner = args.int_args[0];
    const int levels = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1837, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1837, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (levels > 0) {
        all_stats_up(ctx, owner, -levels);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1862_chance_or_self_pp_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1862, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1862, args,
                     "1862 布局=[owner,target,概率,异常,点数]");
    const int owner = args.int_args[0];
    const int points = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1862, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1862, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (points > 0 && g_core->pp_reduce) {
        (void)g_core->pp_reduce(ctx, owner, points);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1929_chance_or_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1929, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1929, args,
                     "1929 布局=[owner,target,概率,异常,种数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1929, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 1929, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (count > 0 && g_core->attach_random_anomalies) {
        (void)g_core->attach_random_anomalies(ctx, target, anomaly_pool_all(), count,
                                               100, owner,
                                              ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2005_chance_or_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2005, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2005, args,
                     "2005 布局=[owner,target,概率,异常,点数]");
    const int target = args.int_args[1];
    const int amount = args.int_args[4];
    EFFECT_ARG_GUARD(args.int_args[0] >= 0 && args.int_args[0] <= 1 && target >= 0
                         && target <= 1,
                     2005, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 2005, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, args.int_args[0], target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (amount > 0) {
        ctx->getPet(target).shield_bank_.add( 0, amount,  2005,
                                              0);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2068_chance_or_round_end_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2068, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2068, args,
                     "2068 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 2068, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 2068, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
     
    register_window_from_now(ctx, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, owner, 2068,
                              1, {owner, target}, &j3_2068_break_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2096_chance_or_attack_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2096, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 2096, args,
                     "2096 布局=[owner,target,概率,异常,状态,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int state_id = args.int_args[4];
    const int rounds = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 2096, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 2096, args,
                     "{1} 须为合法异常码");
    const bool landed = j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3]);
    const bool foe_in_state = g_core && g_core->has_active_anomaly
        && is_valid_abnormal_status_id(state_id)
        && g_core->has_active_anomaly(ctx, target, state_id);
    if (!landed || foe_in_state) {
         
        g_core->seal_skill(ctx, owner, 1 - owner, 2096, false, true, 0, rounds,
                           true, -1, EffectScope::ON_STAGE, false, 100, false);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2176_chance_or_best_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2176, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2176, args,
                     "2176 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 2176, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 2176, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, target, args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (!g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const auto& skills = ctx->getPet(target).skills;
    int best = -1;
    int best_power = -1;
    for (int i = 0; i < static_cast<int>(skills.size()); ++i) {
        const Skills& s = skills[static_cast<std::size_t>(i)];
        if (s.type == SkillType::Attribute) {
            continue;    
        }
        if (s.pp <= 0) {
            continue;    
        }
        if (s.power > best_power) {
            best_power = s.power;
            best = i;
        }
    }
    if (best >= 0) {
        (void)g_core->pp_zero_slot(ctx, target, best, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2530_chance_or_self_dispel(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2530, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2530, args,
                     "2530 布局=[owner,target,概率,异常]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0
                         && args.int_args[1] <= 1,
                     2530, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 2530, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (g_core->dispel_active_anomalies) {
        (void)g_core->dispel_active_anomalies(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2533_chance_or_pp_restore(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2533, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2533, args,
                     "2533 布局=[owner,target,概率,异常,点数]");
    const int owner = args.int_args[0];
    const int points = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2533, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[3]), 2533, args,
                     "{1} 须为合法异常码");
    if (j3_try_main(ctx, owner, args.int_args[1], args.int_args[2], args.int_args[3])) {
        return EffectResult::kOk;
    }
    if (points > 0 && g_core->pp_restore) {
        (void)g_core->pp_restore(ctx, owner, points,  false);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1111, effect_1111_chance_or_amp_extra);
SKILL_EFFECT(1231, effect_1231_chance_or_maxhp_pink);
SKILL_EFFECT(1278, effect_1278_chance_or_immune_reflect);
SKILL_EFFECT(1335, effect_1335_chance_or_stat_drain);
SKILL_EFFECT(1390, effect_1390_chance_or_dodge_window);
SKILL_EFFECT(1482, effect_1482_chance_or_steal_boosts);
SKILL_EFFECT(1660, effect_1660_chance_or_pp_down);
SKILL_EFFECT(1727, effect_1727_chance_or_immune_reflect_pct);
SKILL_EFFECT(1788, effect_1788_chance_or_selfhp_pink);
SKILL_EFFECT(1819, effect_1819_chance_or_anomaly_immune);
SKILL_EFFECT(1823, effect_1823_chance_cascade);
SKILL_EFFECT(1824, effect_1824_chance_or_mark_immune);
SKILL_EFFECT(1837, effect_1837_chance_or_self_all_down);
SKILL_EFFECT(1862, effect_1862_chance_or_self_pp_down);
SKILL_EFFECT(1929, effect_1929_chance_or_random_anomaly);
SKILL_EFFECT(2005, effect_2005_chance_or_shield);
SKILL_EFFECT(2068, effect_2068_chance_or_round_end_break);
SKILL_EFFECT(2096, effect_2096_chance_or_attack_immune);
SKILL_EFFECT(2176, effect_2176_chance_or_best_pp_zero);
SKILL_EFFECT(2530, effect_2530_chance_or_self_dispel);
SKILL_EFFECT(2533, effect_2533_chance_or_pp_restore);
