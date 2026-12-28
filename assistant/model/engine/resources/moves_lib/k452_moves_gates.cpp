 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k2466AuditBase = 1024660000;    
constexpr int k2467AuditBase = 1024670000;
constexpr int k2547AuditBase = 1025470000;

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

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

void bump_use_counter(BattleContext* ctx, int base, int owner) {
    set_storage_int_local(ctx, audit_key_of(base, owner, 8),
                          storage_int_local(ctx, audit_key_of(base, owner, 8)) + 1);
}

 
 
 
 
EffectResult effect_2466_crit_purge_rounds_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2466, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2466, args,
                     "2466 布局=[owner,target]（无行参）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 2466, args,
                     "需要 owner/target ∈ {0,1}");
    bump_use_counter(ctx, k2466AuditBase, owner);
     
    const bool crit = ctx->crit_happened[owner];
    set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 2), crit ? 1 : 0);
    if (!crit) {
        set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
     
    if (g_core && g_core->break_round_effects) {
        const BreakResult br = g_core->break_round_effects(ctx, target);
        set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 0),
                              static_cast<int>(br));
    } else {
        set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (g_core && g_core->clear_stat_boosts) {
        const int cleared = g_core->clear_stat_boosts(ctx, target);
        set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 1), cleared);
    } else {
        set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k2466AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2467_clean_opp_attr_seal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2467, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2467, args,
                     "2467 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 2467, args,
                     "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k2467AuditBase, owner, 0), rounds);
    bump_use_counter(ctx, k2467AuditBase, owner);
     
    const bool clean = !ctx->has_any_active_abnormal_status(target);
    set_storage_int_local(ctx, audit_key_of(k2467AuditBase, owner, 1), clean ? 1 : 0);
    if (!clean) {
        set_storage_int_local(ctx, audit_key_of(k2467AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (rounds <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2467AuditBase, owner, 9), 4);
        return EffectResult::kOk;
    }
     
     
    ctx->grant_skill_invalid(owner, target,  -1,  2467,
                             SealKind::SEAL_ATTRIBUTE,  0,  rounds,
                              false, EffectScope::ON_STAGE);
    const bool live = ctx->rule_center_.has_seal_kind(target, SealKind::SEAL_ATTRIBUTE,
                                                     ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2467AuditBase, owner, 2), live ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k2467AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2547_clean_self_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2547, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2547, args,
                     "2547 布局=[owner,target,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 2547, args,
                     "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 0), chance);
    set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 1), anomaly);
    bump_use_counter(ctx, k2547AuditBase, owner);
     
    const bool no_round = !ctx->has_round_effects(owner)
                          && !ctx->rule_center_.has_round_type(owner);
    set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 2), no_round ? 1 : 0);
     
    bool has_pos = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            has_pos = true;
            break;
        }
    }
    set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 3), has_pos ? 0 : 1);
    if (!no_round || has_pos) {
        set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    if (!is_valid_abnormal_status_id(anomaly)) {
        set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 4), static_cast<int>(r));
    set_storage_int_local(ctx, audit_key_of(k2547AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2466, effect_2466_crit_purge_rounds_boosts)
SKILL_EFFECT(2467, effect_2467_clean_opp_attr_seal)
SKILL_EFFECT(2547, effect_2547_clean_self_anomaly)
