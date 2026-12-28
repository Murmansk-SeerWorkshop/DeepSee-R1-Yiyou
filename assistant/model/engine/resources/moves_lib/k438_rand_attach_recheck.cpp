 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1116AuditBase = 1011160000;    
constexpr int k1624AuditBase = 1016240000;    
constexpr int k2074AuditBase = 1020740000;    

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

 
 
std::vector<int> k438_non_restriction_pool() {
    std::vector<int> pool = anomaly_pool_all();
    pool.erase(std::remove_if(pool.begin(), pool.end(),
                              [](int id) {
                                  return is_restriction_abnormal_status(
                                      static_cast<AbnormalStatusId>(id));
                              }),
               pool.end());
    return pool;
}

 
 
int k438_attach_and_audit(BattleContext* ctx, int owner, int opp, int audit_base,
                          const std::vector<int>& pool, int kinds) {
     
    bool before[kOfficialAbnormalStatusSlotCount] = {};
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        before[id] = g_core->has_active_anomaly(ctx, opp, id);
    }

    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, opp, pool, kinds,  100, owner, ChanceSource::Skill);

    set_storage_int_local(ctx, audit_key(audit_base, owner, 0), kinds);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 1), r.requested);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 2), r.rolled);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 3), r.landed);
    for (int s = 4; s <= 7; ++s) {
        set_storage_int_local(ctx, audit_key(audit_base, owner, s), -1);
    }
    int filled = 4;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId && filled <= 7; ++id) {
        if (!before[id] && g_core->has_active_anomaly(ctx, opp, id)) {
            set_storage_int_local(ctx, audit_key(audit_base, owner, filled), id);
            ++filled;
        }
    }
    set_storage_int_local(ctx, audit_key(audit_base, owner, 8),
                          storage_int_local(ctx, audit_key(audit_base, owner, 8), 0) + 1);
    set_storage_int_local(ctx, audit_key(audit_base, owner, 9), 0);    
    return r.landed;
}

}   

 
 
 
 
 
 
EffectResult effect_1116_random_attach_or_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1116, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1116, args,
                     "1116 布局=[owner,opp,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1116, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(kinds > 0, 1116, args, "需要 种数 > 0");

    if (!g_core || !g_core->attach_random_anomalies || !g_core->break_round_effects) {
        set_storage_int_local(ctx, audit_key(k1116AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1116AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    const int landed = k438_attach_and_audit(ctx, owner, opp, k1116AuditBase,
                                             anomaly_pool_all(), kinds);
    if (landed != 0) {
        set_storage_int_local(ctx, audit_key(k1116AuditBase, owner, 10), 0);    
        return EffectResult::kOk;
    }
    const BreakResult br = g_core->break_round_effects(ctx, opp);
    set_storage_int_local(ctx, audit_key(k1116AuditBase, owner, 10),
                          br == BreakResult::SUCCESS ? 1
                          : br == BreakResult::NO_EFFECTS ? 2
                                                          : 3  );
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1624_gate_random_attach(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1624, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1624, args,
                     "1624 布局=[owner,opp,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1624, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(kinds > 0, 1624, args, "需要 种数 > 0");

    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
     
    const bool cond = !ctx->has_any_active_abnormal_status(opp);
    set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 10), cond ? 1 : 0);
    if (!cond) {
        set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 1), 0);
        set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 2), 0);
        set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 3), 0);
        set_storage_int_local(ctx, audit_key(k1624AuditBase, owner, 8),
                              storage_int_local(ctx, audit_key(k1624AuditBase, owner, 8), 0) + 1);
        return EffectResult::kOk;
    }
    (void)k438_attach_and_audit(ctx, owner, opp, k1624AuditBase, anomaly_pool_all(), kinds);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_2074_random_nonrestriction_attach(BattleContext* ctx,
                                                      const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2074, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2074, args,
                     "2074 布局=[owner,opp,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2074, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(kinds > 0, 2074, args, "需要 种数 > 0");

    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, audit_key(k2074AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k2074AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    (void)k438_attach_and_audit(ctx, owner, opp, k2074AuditBase, k438_non_restriction_pool(),
                                kinds);
    return EffectResult::kOk;
}

SKILL_EFFECT(1116, effect_1116_random_attach_or_break)
SKILL_EFFECT(1624, effect_1624_gate_random_attach)
SKILL_EFFECT(2074, effect_2074_random_nonrestriction_attach)
