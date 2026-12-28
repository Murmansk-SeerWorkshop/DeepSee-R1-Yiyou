 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <numerical-calculation/calculation.h>

#include <utility>
#include <vector>

namespace {

 
constexpr int k2165AuditBase = 1021650100;    
constexpr int k1791AuditBase = 1017910100;    

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
inline bool k477_transfer_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED;
}

 
 
 
 
EffectResult effect_2165_transfer_anomalies_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2165, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2165, args,
                     "2165 布局=[owner,target,吸取量]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int drain = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2165,
                     args, "需要 owner/target ∈ {0,1}");

    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 0), drain);
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 1),
                          storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 1)) + 1);
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 8), ctx->roundCount);

    if (!g_core || !g_core->has_active_anomaly || !g_core->get_abnormal_status_end_round
        || !g_core->dispel_active_anomalies || !g_core->apply_anomaly_raw) {
        set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 10), 2);    
        return EffectResult::kOk;
    }

     
    std::vector<std::pair<int, int>> items;    
    int mask_lo = 0;    
    int mask_hi = 0;    
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (!g_core->has_active_anomaly(ctx, opp, id)) {
            continue;
        }
        const int remain =
            g_core->get_abnormal_status_end_round(ctx, opp, id) - ctx->roundCount;
        if (remain < 1) {
            continue;    
        }
        items.emplace_back(id, remain);
        if (id <= 30) {
            mask_lo |= (1 << id);
        } else {
            mask_hi |= (1 << (id - 31));
        }
    }
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 2),
                          static_cast<int>(items.size()));
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 5), mask_lo);
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 6), mask_hi);
    if (items.empty()) {
        set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 10), 1);    
        return EffectResult::kOk;    
    }

     
    const int dispelled = g_core->dispel_active_anomalies(ctx, opp);
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 4), dispelled);

     
    int landed = 0;
    int first_result = -1;
    int first_code = -1;
    for (const auto& [id, remain] : items) {
        const ApplyAnomalyResult r =
            g_core->apply_anomaly_raw(ctx, self, id, remain,  self);
        if (first_result < 0) {
            first_result = static_cast<int>(r);
            first_code = id;
        }
        if (k477_transfer_landed(r)) {
            ++landed;
        }
    }
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 3), landed);
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 9), first_result);
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 11), first_code);

     
    int drained_declared = 0;
    if (drain > 0) {
        for (int i = 0; i < landed; ++i) {
            (void)g_core->drain_hp_amount(ctx, self, opp, drain);
            drained_declared += drain;
        }
    }
    set_storage_int_local(ctx, audit_key_of(k2165AuditBase, self, 7), drained_declared);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1791_purge_shields_percent_damage(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1791, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1791, args,
                     "1791 布局=[owner,target,低档%,阈值,高档%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct_lo = args.int_args[2];
    const int threshold = args.int_args[3];
    const int pct_hi = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1791,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct_lo >= 0 && pct_hi >= 0 && threshold >= 0, 1791, args,
                     "需要 百分比/阈值 >= 0");

    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 0), pct_lo);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 1), threshold);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 2), pct_hi);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 3),
                          storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 3)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 9), ctx->roundCount);

     
    const int self_total = ctx->getPet(self).shield_bank_.total();
    const int opp_total = ctx->getPet(opp).shield_bank_.total();
    if (self_total <= 0 && opp_total <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 11), 1);    
        return EffectResult::kOk;    
    }

     
    int broken_total = 0;
    if (g_core && g_core->consume_shield) {
        if (self_total > 0) {
            int broken = 0;
            g_core->consume_shield(ctx, self, self_total, &broken);
            broken_total += broken;
        }
        if (opp_total > 0) {
            int broken = 0;
            g_core->consume_shield(ctx, opp, opp_total, &broken);
            broken_total += broken;
        }
    }
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 4), self_total);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 5), opp_total);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 10), broken_total);

     
    const int sum = self_total + opp_total;
    const bool hi = sum > threshold;
    const int pct = hi ? pct_hi : pct_lo;
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 6), sum);
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 7), hi ? 1 : 0);

     
    int amount = 0;
    if (g_core && g_core->deal_pink_damage && sum > 0 && pct > 0) {
        amount = checked_pct_mul(sum, pct - 100, "effect_1791");
        (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE,
                                        self);
    }
    set_storage_int_local(ctx, audit_key_of(k1791AuditBase, self, 8), amount);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2165, effect_2165_transfer_anomalies_drain)
SKILL_EFFECT(1791, effect_1791_purge_shields_percent_damage)
