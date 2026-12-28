 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990718000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

bool has_any_positive_level(BattleContext* ctx, int owner) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            return true;
        }
    }
    return false;
}

 

EffectResult k204_312_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 312, owner)) {
        return EffectResult::kOk;
    }
    const int pct = [&] {
        const int slot = ctx->find_pet_with_soulmark(owner, 312);
        if (slot < 0 || slot > 5) {
            return 0;
        }
        const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        return db.size() > 2 ? db[2] : 0;
    }();
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->heal_amount) {
                return;
            }
            if (ev.actor != owner || ev.target == owner || ev.amount <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 312)
                || !has_any_positive_level(wctx, owner)) {
                return;    
            }
            (void)g_core->heal_amount(wctx, owner, ev.amount * pct / 100);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(312, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k204_312_arm,
                     false,  true)});
