 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <utils/sbs_rand.h>

namespace {

constexpr int k917AuditBase = 1009170000;

inline int key917(int owner, int slot) {
    return k917AuditBase + owner * 16 + slot;
}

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

}   

 
 
 
 
 
EffectResult effect_917_prob_anomaly_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 917, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 917, args,
                     "917 布局=[owner,opp,概率,异常码,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     917, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 917, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(denom > 0, 917, args, "需要 分母 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 917, args, "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }

     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key917(owner, 4), -1);
        set_storage_int_local(ctx, key917(owner, 5), 0);
        set_storage_int_local(ctx, key917(owner, 6), 0);
        set_storage_int_local(ctx, key917(owner, 9), 1);
        return EffectResult::kOk;
    }

    set_storage_int_local(ctx, key917(owner, 0), chance);
    set_storage_int_local(ctx, key917(owner, 1), anomaly);
    set_storage_int_local(ctx, key917(owner, 2), denom);
     
    const int final_pct = ctx->rewrite_anomaly_chance(opp, owner, chance,
                                                      ChanceSource::Skill);
    set_storage_int_local(ctx, key917(owner, 3), final_pct);
    set_storage_int_local(ctx, key917(owner, 9), 0);

     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    set_storage_int_local(ctx, key917(owner, 4), static_cast<int>(r));
    if (anomaly_triggered(r)) {
        set_storage_int_local(ctx, key917(owner, 5), 1);
        set_storage_int_local(ctx, key917(owner, 6), 0);    
        set_storage_int_local(ctx, key917(owner, 7),
                              storage_int_local(ctx, key917(owner, 7), 0) + 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key917(owner, 5), 0);
     
    const int nominal = max_hp_of(ctx, owner) / denom;
    set_storage_int_local(ctx, key917(owner, 6), nominal);
    set_storage_int_local(ctx, key917(owner, 8),
                          storage_int_local(ctx, key917(owner, 8), 0) + 1);
    if (nominal > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, nominal, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(917, effect_917_prob_anomaly_pink)
