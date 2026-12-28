 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990708000;    
constexpr int kBoostFlagBase = 990709000;   

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

bool has_any_level(BattleContext* ctx, int owner, bool positive) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[owner][i];
        if (positive ? lv > 0 : lv < 0) {
            return true;
        }
    }
    return false;
}

 

EffectResult k191_1796_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1796)) {
        return EffectResult::kOk;
    }
    const int key = kBoostFlagBase + owner;
    if (has_any_level(ctx, owner,  true)) {
        ctx->plugin_storage[key] = ctx->roundCount;    
    } else {
        ctx->plugin_storage.erase(key);
    }
    return EffectResult::kOk;
}

 

EffectResult k191_1796_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 1796, owner)) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, 1796);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int ice_pct = db.size() > 0 ? db[0] : 0;
    if (ice_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, ice_pct](BattleContext* c, int bucket_owner) {
            if (bucket_owner != owner || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            const auto it = c->plugin_storage.find(kBoostFlagBase + owner);
            if (it == c->plugin_storage.end()
                || std::any_cast<int>(it->second) != c->roundCount) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1796)) {
                return;
            }
             
             
            (void)g_core->apply_anomaly_checked(
                c, c->opponent(owner), static_cast<int>(AbnormalStatusId::Icebound),
                random_anomaly_duration(), owner, ice_pct, ChanceSource::SoulMark);
        });
    return EffectResult::kOk;
}

 

EffectResult k191_1796_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->stat_reversal || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1796)) {
        return EffectResult::kOk;
    }
    if (!has_any_level(ctx, owner,  false)) {
        return EffectResult::kOk;    
    }
    const int slot = ctx->find_pet_with_soulmark(owner, 1796);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int fixed = db.size() > 1 ? db[1] : 0;
    (void)g_core->stat_reversal(ctx, owner);    
    if (fixed > 0) {
        (void)g_core->deal_pink_damage(ctx, ctx->opponent(owner), fixed, DamageKind::FIXED,
                                       owner);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1796, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k191_1796_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &k191_1796_round_start),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k191_1796_round_end)});
