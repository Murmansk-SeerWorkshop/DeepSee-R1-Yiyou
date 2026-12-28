 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k665ArmKeyBase = 990171100;    

int j78_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
 
EffectResult effect_1104_threshold_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->drain_hp) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || threshold <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp(ctx, owner, target, denom);
    return EffectResult::kOk;
}

 
 
EffectResult effect_665_threshold_mitigate_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int rounds = args.int_args[3];
    const int reduce = args.int_args[4];
    if (owner < 0 || owner > 1 || threshold <= 0 || rounds <= 0 || reduce <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
     
    const int arm_key = k665ArmKeyBase + owner;
    if (j78_stor(ctx, arm_key) != 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[arm_key] = 1;
    const int r0 = ctx->roundCount;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [owner, reduce, r0, rounds](BattleContext* c, int) {
            if (!c || c->roundCount < r0 || c->roundCount > r0 + rounds - 1) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed) {
                return;    
            }
            d.final = std::max(0, d.final - reduce);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1104, effect_1104_threshold_drain)
SKILL_EFFECT(665, effect_665_threshold_mitigate_window)
