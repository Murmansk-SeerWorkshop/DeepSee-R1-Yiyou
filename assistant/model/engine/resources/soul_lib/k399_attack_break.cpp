 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990704000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult soulmark_399_arm(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 399, owner)) {
        return EffectResult::kOk;
    }
    const int pct = [&] {
        if (!ctx) {
            return 0;
        }
        const int slot = ctx->find_pet_with_soulmark(owner, 399);
        if (slot < 0 || slot > 5) {
            return 0;
        }
        const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        return db.size() > 1 ? db[1] : 0;
    }();
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 399)) {
                return;
            }
            const int foe = wctx->opponent(owner);
            if (!roll_soul_percent(*wctx, 399, 0, owner, foe, pct)) {
                return;
            }
            if (g_core && g_core->break_round_effects) {
                (void)g_core->break_round_effects(wctx, foe);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(399, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_399_arm,
                     false,  true)});
