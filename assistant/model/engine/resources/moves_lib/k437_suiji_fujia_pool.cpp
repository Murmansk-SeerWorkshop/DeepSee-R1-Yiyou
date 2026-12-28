 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k846AuditBase = 1008460000;    
constexpr int k851AuditBase = 1008510000;    

inline int key846(int owner, int slot) { return k846AuditBase + owner * 16 + slot; }
inline int key851(int owner, int slot) { return k851AuditBase + owner * 16 + slot; }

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

 
 
std::vector<int> k437_pool_named_five() {
    return {static_cast<int>(AbnormalStatusId::Fear),
            static_cast<int>(AbnormalStatusId::Blind),
            static_cast<int>(AbnormalStatusId::Burn),
            static_cast<int>(AbnormalStatusId::Frostbite),
            static_cast<int>(AbnormalStatusId::Poison)};
}

 
 
 
 
 
 
void k437_attach_and_audit(BattleContext* ctx, int owner, int opp, int audit_base,
                           const std::vector<int>& pool, int pct, int kinds, int declared0) {
     
    bool before[kOfficialAbnormalStatusSlotCount] = {};
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        before[id] = g_core->has_active_anomaly(ctx, opp, id);
    }

    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, opp, pool, kinds, pct, owner, ChanceSource::Skill);

    set_storage_int_local(ctx, audit_base + owner * 16 + 0, declared0);
    set_storage_int_local(ctx, audit_base + owner * 16 + 1, r.requested);
    set_storage_int_local(ctx, audit_base + owner * 16 + 2, r.rolled);
    set_storage_int_local(ctx, audit_base + owner * 16 + 3, r.landed);
    for (int s = 4; s <= 7; ++s) {
        set_storage_int_local(ctx, audit_base + owner * 16 + s, -1);
    }
    int filled = 4;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId && filled <= 7; ++id) {
        if (!before[id] && g_core->has_active_anomaly(ctx, opp, id)) {
            set_storage_int_local(ctx, audit_base + owner * 16 + filled, id);
            ++filled;
        }
    }
    set_storage_int_local(ctx, audit_base + owner * 16 + 8,
                          storage_int_local(ctx, audit_base + owner * 16 + 8, 0) + 1);
    set_storage_int_local(ctx, audit_base + owner * 16 + 9, 0);    
}

}   

 
 
 
 
 
EffectResult effect_846_random_control_anomalies(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 846, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 846, args,
                     "846 布局=[owner,opp,概率,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int kinds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     846, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 846, args,
                     "概率 " + std::to_string(pct) + " 越界（须 ∈ [0,100]）");
    EFFECT_ARG_GUARD(kinds > 0, 846, args, "需要 种数 > 0");

    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, key846(owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key846(owner, 9), 1);
        return EffectResult::kOk;
    }
    k437_attach_and_audit(ctx, owner, opp, k846AuditBase,
                          anomaly_pool_control(), pct, kinds,  pct);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_851_random_named_five(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 851, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 851, args,
                     "851 布局=[owner,opp,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int kinds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     851, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(kinds > 0, 851, args, "需要 种数 > 0");

    if (!g_core || !g_core->attach_random_anomalies) {
        set_storage_int_local(ctx, key851(owner, 9), 2);
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key851(owner, 9), 1);
        return EffectResult::kOk;
    }
    k437_attach_and_audit(ctx, owner, opp, k851AuditBase,
                          k437_pool_named_five(),  100, kinds,  kinds);
    return EffectResult::kOk;
}

SKILL_EFFECT(846, effect_846_random_control_anomalies)
SKILL_EFFECT(851, effect_851_random_named_five)
