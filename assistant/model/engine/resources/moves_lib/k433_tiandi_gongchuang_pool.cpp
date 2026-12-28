 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>

#include <primitives/battle_primitives.h>

namespace {

constexpr int k640AuditBase = 1000640000;    
constexpr int k1339AuditBase = 1003390000;   

inline int key640(int owner, int slot) { return k640AuditBase + owner * 16 + slot; }
inline int key1339(int owner, int slot) { return k1339AuditBase + owner * 16 + slot; }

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

inline bool landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED;
}

 
 
 
 
EffectResult effect_640_hit_predator_double_anomaly(BattleContext* ctx,
                                                    const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 640, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 640, args,
                     "640 布局=[owner,opp,概率,异常码,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     640, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 640, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 640, args, "需要 异常码 ∈ [0,43]");
    EFFECT_ARG_GUARD(rounds > 0, 640, args, "需要 回合数 > 0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key640(owner, 8), 1);
        return EffectResult::kOk;
    }

    set_storage_int_local(ctx, key640(owner, 0), chance);
    set_storage_int_local(ctx, key640(owner, 1), anomaly);
    set_storage_int_local(ctx, key640(owner, 2), rounds);

     
    const bool predator = is_predator(ctx, owner);
    const int declared = predator ? std::min(chance * 2, 100) : chance;
    set_storage_int_local(ctx, key640(owner, 3), predator ? 1 : 0);
    set_storage_int_local(ctx, key640(owner, 4), declared);
     
    const int final_pct = ctx->rewrite_anomaly_chance(opp, owner, declared,
                                                      ChanceSource::Skill);
    set_storage_int_local(ctx, key640(owner, 5), final_pct);

     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, rounds, owner, declared, ChanceSource::Skill);
    set_storage_int_local(ctx, key640(owner, 6), static_cast<int>(r));
    if (landed(r)) {
        set_storage_int_local(ctx, key640(owner, 7),
                              storage_int_local(ctx, key640(owner, 7), 0) + 1);
        set_storage_int_local(ctx, key640(owner, 8), 0);
    } else {
        set_storage_int_local(ctx, key640(owner, 8), 0);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult k433_1339_attack_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int start = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
        return EffectResult::kOk;    
    }
     
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key1339(owner, 5),
                          storage_int_local(ctx, key1339(owner, 5), 0) + 1);
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    if (landed(r)) {
        set_storage_int_local(ctx, key1339(owner, 6),
                              storage_int_local(ctx, key1339(owner, 6), 0) + 1);
        set_storage_int_local(ctx, key1339(owner, 7), 0);
    } else if (r == ApplyAnomalyResult::TARGET_DEFEATED) {
        set_storage_int_local(ctx, key1339(owner, 7), 3);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1339_noanomaly_attack_window(BattleContext* ctx,
                                                 const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1339, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1339, args,
                     "1339 布局=[owner,opp,回合,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1339, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1339, args, "需要 回合数 > 0");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1339, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1339, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }

    set_storage_int_local(ctx, key1339(owner, 0), rounds);
    set_storage_int_local(ctx, key1339(owner, 1), chance);
    set_storage_int_local(ctx, key1339(owner, 2), anomaly);

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key1339(owner, 3), 0);
        set_storage_int_local(ctx, key1339(owner, 4), 0);
        set_storage_int_local(ctx, key1339(owner, 7), 2);
        return EffectResult::kOk;
    }

     
    const bool cond = !ctx->has_any_active_abnormal_status(opp);
    set_storage_int_local(ctx, key1339(owner, 3), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, key1339(owner, 4), 0);
        set_storage_int_local(ctx, key1339(owner, 7), 1);
        return EffectResult::kOk;
    }

     
     
     
    const int start = ctx->round_effect_start_round(owner, rounds,
                                                    EffectWindowKind::NextRounds);
    register_next_rounds_effect(
        ctx, State::BATTLE_FIRST_AFTER_ACTION, owner, 1339, rounds,
        {owner, opp, chance, anomaly, start}, &k433_1339_attack_window_tick);
    register_next_rounds_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION, owner, 1339,
                                rounds, {owner, opp, chance, anomaly, start},
                                &k433_1339_attack_window_tick);
    set_storage_int_local(ctx, key1339(owner, 4), start);
    set_storage_int_local(ctx, key1339(owner, 7), 0);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(640, effect_640_hit_predator_double_anomaly)
SKILL_EFFECT(1339, effect_1339_noanomaly_attack_window)
