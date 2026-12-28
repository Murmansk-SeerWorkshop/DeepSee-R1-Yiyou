 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990719000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult k210_296_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 296, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 296)) {
                return;
            }
            const ElfPet& foe = wctx->getPet(wctx->opponent(owner));
            const int foe_max = resolve_pet_max_hp(foe);
            if (foe_max <= 0 || foe.hp * 2 >= foe_max) {
                return;    
            }
            (void)g_core->apply_anomaly_checked(
                wctx, wctx->opponent(owner), static_cast<int>(AbnormalStatusId::Paralysis),
                random_anomaly_duration(), owner,  6, ChanceSource::SoulMark);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(296, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k210_296_arm,
                     false,  true)});
