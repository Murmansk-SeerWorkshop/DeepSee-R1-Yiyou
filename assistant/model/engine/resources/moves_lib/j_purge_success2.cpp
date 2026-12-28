 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "foe_recovery.h"
#include "ade_d43d5761_carrier.h"
#include "ade_fa7053b3_heal.h"
#include "ade_fa7053b3_common.h"

namespace {

 

 
inline bool purge_succeeded(BattleContext* ctx, int opp) {
    return g_core && g_core->clear_stat_boosts && g_core->clear_stat_boosts(ctx, opp) > 0;
}

 
 
 
inline bool has_no_stat_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return false;
        }
    }
    return true;
}

 
int storage_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
 
EffectResult j2_heal_reduce_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    const int orig = args.int_args[4];
    const int arm = args.int_args[5];
    if (opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    ctx->heal_mod_pct[opp] =
        (ctx->roundCount <= arm + rounds - 1) ? (orig - pct) : orig;
    return EffectResult::kOk;
}

 
void grant_heal_reduce_window(BattleContext* ctx, int owner, int opp, int effect_id,
                              int rounds, int pct) {
    const int orig = ctx->heal_mod_pct[opp];
    ctx->heal_mod_pct[opp] = orig - pct;    
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, effect_id, rounds + 1,
                          {owner, opp, rounds, pct, orig, ctx->roundCount},
                          &j2_heal_reduce_tick);
}

 
 
EffectResult effect_1170_purge_then_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1170, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1170, args,
                     "1170 布局=[owner,target,固伤]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1170,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 1170, args, "需要 固伤 > 0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, amount);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1009_purge_then_all_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1009, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1009, args,
                     "1009 布局=[owner,target,全属性降幅]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int levels = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1009,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(levels > 0, 1009, args, "需要 降幅 > 0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, levels, owner);    
    }
    return EffectResult::kOk;
}

 
 
 
constexpr int kNode994Priority = 990099401;
constexpr int k994ChargesBase = 990099411;    

EffectResult effect_994_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[1];
    if (owner < 0 || owner > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
    const int key = k994ChargesBase + owner;
    const int charges = storage_int(ctx, key);
     
     
     
    if (charges <= 0 || !used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    ctx->plugin_storage[key] = charges - 1;
    return EffectResult::kOk;
}

EffectResult effect_994_purge_then_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 994, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 994, args,
                     "994 布局=[owner,target,次数,先制加成]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 994,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(times > 0 && bonus != 0, 994, args, "需要 次数>0 且 加成≠0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k994ChargesBase + owner] =
        storage_int(ctx, k994ChargesBase + owner) + times;
     
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, kNode994Priority,
                           999, {owner, bonus}, &effect_994_priority_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1037_grant_flush(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int times = args.int_args[1];
    const int pct = args.int_args[2];
    const int arm_round = args.int_args[3];
    if (owner < 0 || owner > 1 || bucket_acting_side(ctx) != owner
        || arm_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
     
     
    ctx->grant_attack_boost(owner, 1037,  times + 1,  pct, BattleContext::BoostConsumption::OnDeclaration);
    return EffectResult::kOk;
}

EffectResult effect_1037_purge_then_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1037, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1037, args,
                     "1037 布局=[owner,target,次数,提升%]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1037,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(times > 0 && pct > 0, 1037, args, "需要 次数>0 且 提升%>0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, times, pct, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1037, 0, owner, 1, EffectArgs(payload), &effect_1037_grant_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1037;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1974_purge_then_pp_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1974, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1974, args,
                     "1974 布局=[owner,target]（0 参效果，装载器注入 owner/target）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1974,
                     args, "需要 owner/target ∈ {0,1}");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    return restore_all_before_cost(ctx, owner, 1974);
}

 
EffectResult effect_1978_purge_anomaly_or_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1978, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1978, args,
                     "1978 布局=[owner,target,概率,异常码,粉伤分母]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1978,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && denom > 0, 1978, args, "需要 概率>0 且 分母>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1978, args,
                     "需要 异常码 ∈ [0,43]");
     
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    if (g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, max_hp_of(ctx, owner) / denom,
                                       DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1361_purge_heal_healblock(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1361, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1361, args,
                     "1361 布局=[owner,target,封回血回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1361,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1361, args, "需要 回合 > 0");
     
    if (has_no_stat_boost(ctx, opp)) {
        skill_heal::block(ctx, owner, 1361, rounds, 0);
    } else if (purge_succeeded(ctx, opp)) {
        (void)heal_max_hp_fraction(ctx, owner, 1);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1864_purge_double_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1864, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1864, args,
                     "1864 布局=[owner,target,概率,异常码,概率2,异常码2]（int_count>=6）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int chance2 = args.int_args[4];
    const int anomaly2 = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1864,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0 && chance2 > 0, 1864, args, "需要 两段概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly) && is_valid_abnormal_status_id(anomaly2),
                     1864, args, "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    if (!purge_succeeded(ctx, opp)) return EffectResult::kOk;
    if (anomaly_triggered(g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill))) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, owner, anomaly2, random_anomaly_duration(),
                                        owner, chance2, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1897_purge_cap_healreduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1897, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1897, args,
                     "1897 布局=[owner,target,回合,锁伤上限,回合2,减少%]（int_count>=6）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int cap = args.int_args[3];
    const int rounds2 = args.int_args[4];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1897,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && cap > 0 && rounds2 > 0 && pct > 0, 1897, args,
                     "需要 回合/上限/回合2/减少% 均 > 0");
     
    if (has_no_stat_boost(ctx, opp)) {
        if (pct == 100) {
            const int epoch = ctx->round_effect_valid_id[opp];
            ctx->rule_center_.grant_carrier(opp, 1897, rounds2, ctx->round_effect_start_round(owner, rounds2),
                                             EffectScope::ON_STAGE, epoch);
            ctx->grant_immunity(opp, ImmunityType::HEAL_BLOCK, coverage_all(), 0, rounds2,
                                0, false, EffectScope::ON_STAGE, 0, 1897, ImmunityTier::Modern,
                                [opp, epoch](const BattleContext* c, int) {
                                    return c->round_effect_valid_id[opp] == epoch;
                                });
        } else {
            foe_bound::reduce_recovery(ctx, opp, 1897, rounds2, pct);
        }
        return EffectResult::kOk;
    }
    if (!purge_succeeded(ctx, opp)) return EffectResult::kOk;
     
    const int r0 = ctx->round_effect_start_round(owner, rounds);
    const int epoch = ctx->round_effect_valid_id[opp];
    ctx->rule_center_.grant_carrier(opp, 1897, rounds, r0, EffectScope::ON_STAGE, epoch);
    ctx->register_damage_effect(
        DamagePhase::CAP, opp, DamageEffectCategory::MITIGATE,
        [opp, rounds, cap, r0, epoch](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != opp) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != opp || !d.isRed || d.final <= 0) {
                return;
            }
            if (c->roundCount < r0 || c->roundCount >= r0 + rounds ||
                c->round_effect_valid_id[opp] != epoch) {
                return;
            }
            if (c->ws.attack_credential[d.attackerId].ignore_damage_limit) {
                return;    
            }
            if (d.final > cap) {
                d.final = cap;
            }
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1869_purge_then_hood(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1869, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1869, args,
                     "1869 布局=[owner,target,护罩点数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1869,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 1869, args, "需要 护罩点数 > 0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    ctx->getPet(owner).hood_bank_.add( 0, amount,  1869,
                                       0);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2227_purge_then_switch_lock(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2227, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2227, args,
                     "2227 布局=[owner,target,锁切回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2227,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 2227, args, "需要 回合 > 0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_switch_lock(owner, 2227, opp, rounds, ctx->roundCount + 1);
    return EffectResult::kOk;
}

 
EffectResult effect_2241_purge_then_healreduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2241, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2241, args,
                     "2241 布局=[owner,target,回合,减少%]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2241,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 2241, args, "需要 回合>0 且 减少%>0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    grant_heal_reduce_window(ctx, owner, opp, 2241, rounds, pct);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_827_purge_then_first_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 827, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 827, args,
                     "827 布局=[owner,target,必先回合,翻倍回合]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int rounds2 = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 827,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && rounds2 > 0, 827, args, "需要 两段回合 > 0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 827, rounds,
                                {owner, 1 - owner,  9}, &effect_set_guaranteed_first);
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 827, rounds2,
                                {owner, 1 - owner,  100}, &effect_set_damage_amp_extra);
    return EffectResult::kOk;
}

 
 
 
constexpr int kNode988Seal = 990099431;

EffectResult effect_988_seal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->seal_skill) {
        (void)g_core->seal_skill(ctx,  owner,  opp,  988,
                                  true,  true,  1,
                                  rounds,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
    }
    return EffectResult::kOk;
}

EffectResult effect_988_purge_then_seal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 988, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 988, args,
                     "988 布局=[owner,target,封技回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 988,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 988, args, "需要 回合 > 0");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, kNode988Seal,
                                 1, {owner, opp, rounds}, &effect_988_seal_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_2558_purge_then_triple_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2558, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2558, args,
                     "2558 布局=[owner,target,异常码×3]（int_count>=5）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int a1 = args.int_args[2];
    const int a2 = args.int_args[3];
    const int a3 = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 2558,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(a1) && is_valid_abnormal_status_id(a2)
                         && is_valid_abnormal_status_id(a3), 2558, args,
                     "需要 异常码 ∈ [0,43]");
    if (!purge_succeeded(ctx, opp)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    for (const int status : {a1, a2, a3}) {
        (void)g_core->apply_anomaly_checked(ctx, opp, status, random_anomaly_duration(),
                                            owner,  100, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1170, effect_1170_purge_then_fixed)
SKILL_EFFECT(1009, effect_1009_purge_then_all_down)
SKILL_EFFECT(994, effect_994_purge_then_priority)
SKILL_EFFECT(1037, effect_1037_purge_then_boost)
SKILL_EFFECT(1974, effect_1974_purge_then_pp_full)
SKILL_EFFECT(1978, effect_1978_purge_anomaly_or_pink)
SKILL_EFFECT(1361, effect_1361_purge_heal_healblock)
SKILL_EFFECT(1864, effect_1864_purge_double_anomaly)
SKILL_EFFECT(1897, effect_1897_purge_cap_healreduce)
SKILL_EFFECT(1869, effect_1869_purge_then_hood)
SKILL_EFFECT(2227, effect_2227_purge_then_switch_lock)
SKILL_EFFECT(2241, effect_2241_purge_then_healreduce)
SKILL_EFFECT(827, effect_827_purge_then_first_double)
SKILL_EFFECT(988, effect_988_purge_then_seal)
SKILL_EFFECT(2558, effect_2558_purge_then_triple_anomaly)
 
