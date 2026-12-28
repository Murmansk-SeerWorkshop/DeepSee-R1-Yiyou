 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990706000;    
constexpr int kPendingKeyBase = 990707000;  

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult k189_1016_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 1016, owner)) {
        return EffectResult::kOk;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, 1016);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int threshold = db.size() > 0 ? db[0] : 0;
    const int ice_pct = db.size() > 1 ? db[1] : 0;
    const int preempt_flag = db.size() > 3 ? db[3] : 0;
    if (threshold <= 0 || (ice_pct <= 0 && preempt_flag <= 0)) {
        return EffectResult::kOk;
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, threshold, ice_pct, preempt_flag](BattleContext* c, int bucket_owner) {
            if (bucket_owner != owner || !g_core) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1016)) {
                return;
            }
            if (d.final > threshold) {
                 
                if (ice_pct > 0 && g_core->apply_anomaly_checked) {
                    (void)g_core->apply_anomaly_checked(
                        c, c->opponent(owner), static_cast<int>(AbnormalStatusId::Icebound),
                        random_anomaly_duration(), owner, ice_pct, ChanceSource::SoulMark);
                }
            } else if (d.final < threshold && preempt_flag > 0) {
                c->plugin_storage[kPendingKeyBase + owner] = 1;    
            }
        });
    return EffectResult::kOk;
}

 

EffectResult k189_1016_fmr_consume(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1016)) {
        return EffectResult::kOk;
    }
    const int key = kPendingKeyBase + owner;
    if (!ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(key);    
    const int slot = ctx->find_pet_with_soulmark(owner, 1016);
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 3 && db[3] > 0) {
        ctx->ws.preemptive_level[owner] += 1;    
    }
    if (db.size() > 4 && db[4] > 0) {
        ctx->ws.must_crit[owner] = true;    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1016, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k189_1016_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &k189_1016_fmr_consume)});
