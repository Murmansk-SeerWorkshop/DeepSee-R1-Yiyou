 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
constexpr int k151AuditBase = 1001510100;    
constexpr int k121AuditBase = 1001210000;    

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

 
bool k483_anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::CONVERTED;
}

 
bool k483_target_burned(BattleContext* ctx, int target) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    return g_core->has_active_anomaly(ctx, target,
                                      static_cast<int>(AbnormalStatusId::Burn));
}

 
 
 
 
bool k483_same_element(BattleContext* ctx, int a, int b) {
    if (!ctx || a < 0 || a > 1 || b < 0 || b > 1) {
        return false;
    }
    for (int i = 0; i < 2; ++i) {
        const int ea = ctx->ws.view_elementalAttributes[a][i];
        if (ea <= 0) {
            continue;    
        }
        for (int j = 0; j < 2; ++j) {
            const int eb = ctx->ws.view_elementalAttributes[b][j];
            if (eb > 0 && ea == eb) {
                return true;
            }
        }
    }
    return false;
}

 
 
 
EffectResult effect_151_burn_branch_fatigue(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 151, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 151, args,
                     "151 布局=[owner,target,烧伤档%,非烧伤档%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int burn_pct = args.int_args[2];
    const int clean_pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 151,
                     args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(burn_pct >= 0 && burn_pct <= 100 && clean_pct >= 0 && clean_pct <= 100,
                     151, args, "需要 两档概率 ∈ [0,100]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
     
    const bool burned = k483_target_burned(ctx, opp);
    const int chance = burned ? burn_pct : clean_pct;
     
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, static_cast<int>(AbnormalStatusId::Fatigue),  1,
        self, chance, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 0), burned ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 1),
                          k483_anomaly_landed(r) ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 3), chance);
    set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 4),
                          static_cast<int>(r));
    set_storage_int_local(ctx, audit_key_of(k151AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k151AuditBase, self, 8)) + 1);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_121_same_element_paralysis(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 121, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 121, args,
                     "121 布局=[owner,target,%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 121,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 121, args, "需要 {0} ∈ [0,100]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    const bool same_elem = k483_same_element(ctx, self, opp);
    set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 0), same_elem ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 3), chance);
    set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k121AuditBase, self, 8)) + 1);
    if (!same_elem) {
        return EffectResult::kOk;    
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, static_cast<int>(AbnormalStatusId::Paralysis), random_anomaly_duration(),
        self, chance, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 1),
                          k483_anomaly_landed(r) ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k121AuditBase, self, 4),
                          static_cast<int>(r));
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(151, effect_151_burn_branch_fatigue)
SKILL_EFFECT(121, effect_121_same_element_paralysis)
