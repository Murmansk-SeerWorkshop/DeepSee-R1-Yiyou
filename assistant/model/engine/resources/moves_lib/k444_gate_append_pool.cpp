 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <numerical-calculation/calculation.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int k1680AuditBase = 1016800000;    
constexpr int k996AuditBase  = 1009960000;    
constexpr int k825AuditBase  = 1008250000;    
constexpr int k1477AuditBase = 1014770000;    

inline int audit_key(int base, int owner, int slot) { return base + owner * 16 + slot; }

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

void bump_use_count(BattleContext* ctx, int base, int owner) {
    set_storage_int_local(ctx, audit_key(base, owner, 8),
                          storage_int_local(ctx, audit_key(base, owner, 8), 0) + 1);
}

 
int count_boost_kinds(const BattleContext* ctx, int side) {
    int kinds = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++kinds;
        }
    }
    return kinds;
}

 
 
 
 
 
 
 
EffectResult effect_1680_no_anomaly_true_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1680, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1680, args,
                     "1680 布局=[owner,opp,n]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1680, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 1680, args, "需要 n > 0");

    set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 0), amount);
    if (!g_core || !g_core->deal_true_damage) {
        set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
     
    const int opp_anomaly = ctx->has_any_active_abnormal_status(opp) ? 1 : 0;
    set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 2), opp_anomaly);
    const bool cond = opp_anomaly == 0;
    set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 1), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 3), 0);
        set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 4), 0);
        bump_use_count(ctx, k1680AuditBase, owner);
        set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 9), 0);
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(opp).hp;
    g_core->deal_true_damage(ctx, opp, amount, owner);
    const int dealt = before - ctx->getPet(opp).hp;
    set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 3), amount);
    set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 4), dealt);
    bump_use_count(ctx, k1680AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1680AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_996_hp_high_percent_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 996, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 996, args,
                     "996 布局=[owner,opp,denom,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     996, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && pct > 0, 996, args, "需要 denom/pct > 0");

    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 0), denom);
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 1), pct);
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    const int threshold = max_hp_of(ctx, owner) / denom;
    const int self_hp = ctx->getPet(owner).hp;
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 3), threshold);
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 4), self_hp);
    const bool cond = self_hp > threshold;    
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 2), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 5), 0);
        set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 6), 0);
        bump_use_count(ctx, k996AuditBase, owner);
        set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 9), 0);
        return EffectResult::kOk;
    }
     
    const int dmg = checked_pct_mul(self_hp, pct - 100, "996 自身体力百分比乘区");
    const int before = ctx->getPet(opp).hp;
    (void)g_core->deal_pink_damage(ctx, opp, dmg, DamageKind::PERCENT_VALUE, owner);
    const int dealt = before - ctx->getPet(opp).hp;
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 5), dmg);
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 6), dealt);
    bump_use_count(ctx, k996AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k996AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_825_opp_boost_percent_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 825, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 825, args,
                     "825 布局=[owner,opp,denom]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     825, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 825, args, "需要 denom > 0");

    set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 0), denom);
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    const int boost_kinds = count_boost_kinds(ctx, opp);
    set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 1), boost_kinds);
    const bool cond = boost_kinds > 0;
    set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 2), cond ? 1 : 0);
    const int dmg = std::max(1, max_hp_of(ctx, opp) / denom);
    set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 3), dmg);
    if (!cond) {
        set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 4), 0);
        bump_use_count(ctx, k825AuditBase, owner);
        set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 9), 0);
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(opp).hp;
    (void)g_core->deal_pink_damage(ctx, opp, dmg, DamageKind::PERCENT_VALUE, owner);
    const int dealt = before - ctx->getPet(opp).hp;
    set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 4), dealt);
    bump_use_count(ctx, k825AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k825AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult effect_1477_clear_both_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1477, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1477, args,
                     "1477 布局=[owner,opp,denom]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1477, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1477, args, "需要 denom > 0");

    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 0), denom);
    if (!g_core || !g_core->clear_stat_boosts || !g_core->drain_hp) {
        set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
     
    const int cleared_self = g_core->clear_stat_boosts_as(ctx, owner, owner);
    const int cleared_opp = g_core->clear_stat_boosts(ctx, opp);
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 1), cleared_self);
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 2), cleared_opp);
    const bool any_success = cleared_self > 0 || cleared_opp > 0;
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 3), any_success ? 1 : 0);
    if (!any_success) {
        set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 4), 0);
        set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 5), 0);
        bump_use_count(ctx, k1477AuditBase, owner);
        set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
     
    const int foe_before = ctx->getPet(opp).hp;
    const int self_before = ctx->getPet(owner).hp;
    const DrainHpResult dr = g_core->drain_hp(ctx,  owner,  opp, denom);
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 4), foe_before - ctx->getPet(opp).hp);
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 5), ctx->getPet(owner).hp - self_before);
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 6), static_cast<int>(dr));
    bump_use_count(ctx, k1477AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1477AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1680, effect_1680_no_anomaly_true_damage)
SKILL_EFFECT(996, effect_996_hp_high_percent_damage)
SKILL_EFFECT(825, effect_825_opp_boost_percent_damage)
SKILL_EFFECT(1477, effect_1477_clear_both_drain)
