 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990723000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

int row_db(BattleContext* ctx, int owner, int mark_id, int idx, int fallback) {
    const int slot = ctx->find_pet_with_soulmark(owner, mark_id);
    if (slot < 0 || slot > 5) {
        return fallback;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    return static_cast<int>(db.size()) > idx ? db[idx] : fallback;
}

 

EffectResult k216_628_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 628, owner)) {
        return EffectResult::kOk;
    }
    const int paralysis_pct = row_db(ctx, owner, 628, 0, 0);
    const int heal_pct = row_db(ctx, owner, 628, 3, 0);
    if (paralysis_pct <= 0 && heal_pct <= 0) {
        return EffectResult::kOk;
    }
    if (paralysis_pct > 0) {
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner, paralysis_pct](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.actor != owner) {
                    return;    
                }
                if (!onstage_has_soul_mark(wctx, owner, 628)) {
                    return;
                }
                (void)g_core->apply_anomaly_checked(
                    wctx, wctx->opponent(owner),
                    static_cast<int>(AbnormalStatusId::Paralysis), random_anomaly_duration(),
                    owner, paralysis_pct, ChanceSource::SoulMark);
            },
            WatcherScope::TEAM);
    }
    if (heal_pct > 0) {
         
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, heal_pct](BattleContext* c, int bucket_owner) {
                if (bucket_owner != owner || !g_core || !g_core->heal_amount) {
                    return;
                }
                const DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, 628)) {
                    return;
                }
                (void)g_core->heal_amount(c, owner, d.final * heal_pct / 100);
            });
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(628, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k216_628_arm,
                     false,  true)});
