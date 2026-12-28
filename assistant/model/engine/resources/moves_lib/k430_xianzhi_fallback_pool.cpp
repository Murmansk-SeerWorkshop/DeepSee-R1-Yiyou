 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <utils/sbs_rand.h>

namespace {

constexpr int k1079AuditBase = 1010790000;
constexpr int k1722AuditBase = 1017220000;

inline int key1079(int owner, int slot) { return k1079AuditBase + owner * 16 + slot; }
inline int key1722(int owner, int slot) { return k1722AuditBase + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
 
EffectResult k430_preempt_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[2];
    if (self < 0 || self > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    if (!selected_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += bonus;
    return EffectResult::kOk;
}

}   

 
 
 
 
EffectResult effect_1079_hit_prob_preempt_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1079, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1079, args,
                     "1079 布局=[owner,opp,概率,异常码,回合,先制]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    const int bonus = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1079, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1079, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1079, args, "需要 异常码 ∈ [0,43]");
    EFFECT_ARG_GUARD(rounds > 0, 1079, args, "需要 回合数 > 0");
    EFFECT_ARG_GUARD(bonus > 0, 1079, args, "需要 先制量 > 0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key1079(owner, 5), -1);
        set_storage_int_local(ctx, key1079(owner, 6), 0);
        set_storage_int_local(ctx, key1079(owner, 7), 0);
        set_storage_int_local(ctx, key1079(owner, 10), 1);
        return EffectResult::kOk;
    }

    set_storage_int_local(ctx, key1079(owner, 0), chance);
    set_storage_int_local(ctx, key1079(owner, 1), anomaly);
    set_storage_int_local(ctx, key1079(owner, 2), rounds);
    set_storage_int_local(ctx, key1079(owner, 3), bonus);
     
    const int final_pct = ctx->rewrite_anomaly_chance(opp, owner, chance,
                                                      ChanceSource::Skill);
    set_storage_int_local(ctx, key1079(owner, 4), final_pct);
    set_storage_int_local(ctx, key1079(owner, 10), 0);

     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    set_storage_int_local(ctx, key1079(owner, 5), static_cast<int>(r));
    if (anomaly_triggered(r)) {
        set_storage_int_local(ctx, key1079(owner, 6), 1);
        set_storage_int_local(ctx, key1079(owner, 7), 0);    
        set_storage_int_local(ctx, key1079(owner, 8),
                              storage_int_local(ctx, key1079(owner, 8), 0) + 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key1079(owner, 6), 0);
     
    const int start = register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                  1079, rounds, {owner, opp, bonus},
                                                  &k430_preempt_tick);
    set_storage_int_local(ctx, key1079(owner, 7), start);
    set_storage_int_local(ctx, key1079(owner, 9),
                          storage_int_local(ctx, key1079(owner, 9), 0) + 1);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1722_no_crit_preempt(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1722, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1722, args,
                     "1722 布局=[owner,opp,回合,先制]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1722, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1722, args, "需要 回合数 > 0");
    EFFECT_ARG_GUARD(bonus > 0, 1722, args, "需要 先制量 > 0");

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key1722(owner, 2), ctx->crit_happened[owner] ? 1 : 0);
        set_storage_int_local(ctx, key1722(owner, 3), 0);
        set_storage_int_local(ctx, key1722(owner, 5), 2);
        return EffectResult::kOk;
    }

    set_storage_int_local(ctx, key1722(owner, 0), rounds);
    set_storage_int_local(ctx, key1722(owner, 1), bonus);
     
     
    const int crit = ctx->crit_happened[owner] ? 1 : 0;
    set_storage_int_local(ctx, key1722(owner, 2), crit);
    set_storage_int_local(ctx, key1722(owner, 5), 0);
    if (crit) {
        set_storage_int_local(ctx, key1722(owner, 3), 0);    
        set_storage_int_local(ctx, key1722(owner, 5), 1);
        return EffectResult::kOk;
    }
     
    const int start = register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                  1722, rounds, {owner, opp, bonus},
                                                  &k430_preempt_tick);
    set_storage_int_local(ctx, key1722(owner, 3), start);
    set_storage_int_local(ctx, key1722(owner, 4),
                          storage_int_local(ctx, key1722(owner, 4), 0) + 1);
    return EffectResult::kOk;
}

SKILL_EFFECT(1079, effect_1079_hit_prob_preempt_fallback);
SKILL_EFFECT(1722, effect_1722_no_crit_preempt);
