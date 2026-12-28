 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int k637AuditBase = 1006370100;    
constexpr int k546AuditBase = 1005460100;    
constexpr int k546ResBase   = 1005460200;    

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

 
 
constexpr int kOfficialToEngineSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
bool k475_has_any_anomaly(BattleContext* ctx, int target) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, target, id)) {
            return true;
        }
    }
    return false;
}

 
 
 
int k475_apply_level_delta(BattleContext* ctx, int target, int engine_slot, int delta, int actor) {
    if (delta == 0) {
        return -1;
    }
    if (delta < 0) {
        if (g_core && g_core->stat_drop) {
            return static_cast<int>(g_core->stat_drop(ctx, target, engine_slot, -delta, actor));
        }
        return -1;
    }
    if (g_core && g_core->stat_change) {
        return static_cast<int>(g_core->stat_change(ctx, target, engine_slot, delta));
    }
    return -1;
}

 
 
 
EffectResult effect_637_stat_change_on_opp_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 637, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 637, args,
                     "637 布局=[owner,target,官方槽,变化量]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int official_slot = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     637, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(official_slot >= 0 && official_slot < 6, 637, args,
                     "需要 {0} 为官方槽位 0..5（攻/防/特攻/特防/速/命中）");
    if (!g_core || !g_core->has_active_anomaly
        || (!g_core->stat_drop && !g_core->stat_change)) {
        set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }

     
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 0), official_slot);
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 1), delta);

     
    const bool gate = k475_has_any_anomaly(ctx, opp);
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 2), gate ? 1 : 0);
    if (!gate) {
        return EffectResult::kOk;    
    }

    const int engine_slot = kOfficialToEngineSlot[official_slot];
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 5), engine_slot);
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 3), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k637AuditBase, self, 8)) + 1);
    const int r = k475_apply_level_delta(ctx, opp, engine_slot, delta, self);
    set_storage_int_local(ctx, audit_key_of(k637AuditBase, self, 4), r);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_546_conditional_multi_stat_change(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 546, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 546, args,
                     "546 布局=[owner,target,条件异常码,攻,防,特攻,特防,速,命中]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int cond = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     546, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(cond), 546, args,
                     "需要 {0} 为合法异常状态码 ∈ [0,43]");
    if (!g_core || !g_core->has_active_anomaly
        || (!g_core->stat_drop && !g_core->stat_change)) {
        set_storage_int_local(ctx, audit_key_of(k546AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }

     
    set_storage_int_local(ctx, audit_key_of(k546AuditBase, self, 0), cond);

     
    const bool gate = g_core->has_active_anomaly(ctx, opp, cond);
    set_storage_int_local(ctx, audit_key_of(k546AuditBase, self, 1), gate ? 1 : 0);
    int mask = 0;
    for (int i = 0; i < 6; ++i) {
        if (args.int_args[3 + i] != 0) {
            mask |= (1 << i);
        }
    }
    set_storage_int_local(ctx, audit_key_of(k546AuditBase, self, 4), mask);
    if (!gate) {
        return EffectResult::kOk;    
    }

    set_storage_int_local(ctx, audit_key_of(k546AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k546AuditBase, self, 3),
                          storage_int_local(ctx, audit_key_of(k546AuditBase, self, 3)) + 1);
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[3 + i];
        const int engine_slot = kOfficialToEngineSlot[i];
        const int r = k475_apply_level_delta(ctx, opp, engine_slot, delta, self);
        set_storage_int_local(ctx, audit_key_of(k546ResBase, self, i), r);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(637, effect_637_stat_change_on_opp_anomaly)
SKILL_EFFECT(546, effect_546_conditional_multi_stat_change)
