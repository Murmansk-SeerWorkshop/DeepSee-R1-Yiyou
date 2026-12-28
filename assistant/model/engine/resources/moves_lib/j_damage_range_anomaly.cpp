 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <functional>

namespace {

constexpr int k748AuditBase = 991748100;     
constexpr int k748GuardBase = 991748200;     
constexpr int k1539AuditBase = 991539100;    
constexpr int k1539FallbackBase = 991539101;   
constexpr int k1539GuardBase = 991539200;    

int j310_storage_int(const BattleContext* ctx, int key, int fallback = -999) {
    if (!ctx) {
        return fallback;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return fallback;
    }
    return any_int_or(it->second, fallback);
}

 
 
 
 
 
void j310_arm_detect(BattleContext* ctx, int owner, int target, int guard_base,
                      std::function<bool(int)> hit,
                      std::function<void(BattleContext*, int)> on_pass) {
    if (!ctx || !hit || !on_pass) {
        return;
    }
    const int token = ctx->skill_use_seq[owner];
    ctx->plugin_storage[guard_base + owner] = token;
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, guard_base, hit, token, on_pass](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (j310_storage_int(c, guard_base + owner) != token) {
                return;    
            }
            if (c->skill_use_seq[owner] != token) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target) {
                return;
            }
            if (!d.isRed) {
                return;    
            }
            if (!hit(d.final)) {
                return;
            }
            c->plugin_storage[guard_base + owner] = -1;    
            on_pass(c, d.final);
        });
}

 
 
EffectResult effect_748_damage_range_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 748, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 748, args,
                     "748 布局=[owner,target,下限,上限,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     748, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(lo >= 0 && hi >= 0, 748, args, "需要 下限>=0 且 上限>=0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 748, args, "需要 异常码 ∈ [0,43]");
    j310_arm_detect(ctx, owner, target, k748GuardBase,
                    [lo, hi](int final_damage) { return final_damage >= lo && final_damage <= hi; },
                    [owner, target, anomaly](BattleContext* c, int final_damage) {
        c->plugin_storage[k748AuditBase + owner] = final_damage;
        if (!g_core || !g_core->apply_anomaly_checked) {
            return;
        }
         
        (void)g_core->apply_anomaly_checked(c, target, anomaly, random_anomaly_duration(), owner,
                                             100, ChanceSource::Skill);
    });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1539_damage_over_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1539, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1539, args,
                     "1539 布局=[owner,target,阈值,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1539, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold >= 0, 1539, args, "需要 阈值>=0");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 1539, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1539, args, "需要 异常码 ∈ [0,43]");
    j310_arm_detect(ctx, owner, target, k1539GuardBase,
                    [](int) { return true; },
                    [owner, target, chance, anomaly, threshold](BattleContext* c, int final_damage) {
        c->plugin_storage[k1539AuditBase + owner] = final_damage;
        if (!g_core || !g_core->apply_anomaly_checked) {
            return;
        }
        if (final_damage > threshold && anomaly_triggered(g_core->apply_anomaly_checked(
                c, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill)))
            return;
         
        c->plugin_storage[k1539FallbackBase + owner] =
            j310_storage_int(c, k1539FallbackBase + owner, 0) + 1;
        if (g_core->break_round_effects) {
            (void)g_core->break_round_effects(c, target);
        }
    });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(748, effect_748_damage_range_anomaly)
SKILL_EFFECT(1539, effect_1539_damage_over_anomaly)
