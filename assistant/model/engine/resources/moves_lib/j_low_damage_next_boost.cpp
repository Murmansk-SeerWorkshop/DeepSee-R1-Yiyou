 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <functional>

namespace {

constexpr int k918AuditBase = 991918100;    
constexpr int k918GrantBase = 991918101;    
constexpr int k918GuardBase = 991918200;    
constexpr int k1016AuditBase = 991016100;   
constexpr int k1016GrantBase = 991016101;   
constexpr int k1016GuardBase = 991016200;   

int j309_storage_int(const BattleContext* ctx, int key, int fallback = -999) {
    if (!ctx) {
        return fallback;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return fallback;
    }
    return any_int_or(it->second, fallback);
}

 
 
 
 
 
 
void j309_arm_below_detect(BattleContext* ctx, int owner, int target, int guard_base, int threshold,
                            std::function<void(BattleContext*, int)> on_pass) {
    if (!ctx || !on_pass) {
        return;
    }
    const int token = ctx->skill_use_seq[owner];
    ctx->plugin_storage[guard_base + owner] = token;
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, guard_base, threshold, token, on_pass](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (j309_storage_int(c, guard_base + owner) != token) {
                return;    
            }
            if (c->skill_use_seq[owner] != token) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target) {
                return;
            }
            if (!d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final >= threshold) {
                return;    
            }
            c->plugin_storage[guard_base + owner] = -1;    
            on_pass(c, d.final);
        });
}

 
 
EffectResult effect_918_low_damage_next_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 918, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 918, args,
                     "918 布局=[owner,target,阈值,次数,提升%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int times = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     918, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold >= 0 && times >= 0, 918, args, "需要 阈值>=0 且 次数>=0");
    j309_arm_below_detect(ctx, owner, target, k918GuardBase, threshold,
                          [owner, times, pct](BattleContext* c, int final_damage) {
        c->plugin_storage[k918AuditBase + owner] = final_damage;
         
        c->grant_attack_boost(owner, 918,  times + 1,  pct, BattleContext::BoostConsumption::OnDeclaration);
        c->plugin_storage[k918GrantBase + owner] = times + 1;
    });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1016_low_damage_next_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1016, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1016, args,
                     "1016 布局=[owner,target,阈值,次数,提升%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int times = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1016, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold >= 0 && times >= 0, 1016, args, "需要 阈值>=0 且 次数>=0");
    j309_arm_below_detect(ctx, owner, target, k1016GuardBase, threshold,
                          [owner, times, pct](BattleContext* c, int final_damage) {
        c->plugin_storage[k1016AuditBase + owner] = final_damage;
        c->grant_attack_boost(owner, 1016,  times + 1,  pct, BattleContext::BoostConsumption::OnDeclaration);
        c->plugin_storage[k1016GrantBase + owner] = times + 1;
    });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(918, effect_918_low_damage_next_boost)
SKILL_EFFECT(1016, effect_1016_low_damage_next_boost)
