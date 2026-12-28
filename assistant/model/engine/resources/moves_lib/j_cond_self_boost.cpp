 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <array>

namespace {

constexpr int k763AuditBase = 990763100;
constexpr int k1425AuditBase = 991425100;
constexpr int k1425GuardBase = 991425200;

 
 
constexpr int kOfficialStatToSlot[6] = {0, 2, 1, 3, 4, 5};

 
bool j256_no_positive_level(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            return false;
        }
    }
    return true;
}

 
int j256_apply_six(BattleContext* ctx, int owner, const int* deltas) {
    if (!ctx || !g_core || !g_core->stat_change || owner < 0 || owner > 1 || !deltas) {
        return 0;
    }
    int mask = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (deltas[i] != 0) {
            (void)g_core->stat_change(ctx, owner, kOfficialStatToSlot[i], deltas[i]);
            mask |= (1 << i);
        }
    }
    return mask;
}

int j256_storage_int(BattleContext* ctx, int key, int fallback = -999) {
    if (!ctx) {
        return fallback;
    }
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? fallback : any_int_or(it->second, fallback);
}

 
 
EffectResult effect_763_no_boost_self_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 763, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 763, args,
                     "763 布局=[owner,target,d0..d5]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     763, args, "需要 owner/target ∈ {0,1}");
    if (!j256_no_positive_level(ctx, owner)) {
        ctx->plugin_storage[k763AuditBase + owner] = -1;    
        return EffectResult::kOk;
    }
    const int mask = j256_apply_six(ctx, owner, args.int_args + 2);
    ctx->plugin_storage[k763AuditBase + owner] = mask;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1425_low_damage_self_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1425, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 1425, args,
                     "1425 布局=[owner,target,阈值,d0..d5]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1425, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold >= 0, 1425, args, "需要 阈值 >= 0");

    const int token = ctx->skill_use_seq[owner];
    ctx->plugin_storage[k1425GuardBase + owner] = token;
    ctx->plugin_storage[k1425AuditBase + owner] = -1;    
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, token, deltas = std::array<int, 6>{
             args.int_args[3], args.int_args[4], args.int_args[5],
             args.int_args[6], args.int_args[7], args.int_args[8]}](BattleContext* c,
                                                                   int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (j256_storage_int(c, k1425GuardBase + owner) != token) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target) {
                return;
            }
            if (!d.isRed || d.final <= 0 || d.final >= threshold) {
                return;    
            }
            c->plugin_storage[k1425GuardBase + owner] = -1;    
            c->plugin_storage[k1425AuditBase + owner] = d.final;
            (void)j256_apply_six(c, owner, deltas.data());
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(763, effect_763_no_boost_self_stats)
SKILL_EFFECT(1425, effect_1425_low_damage_self_stats)
