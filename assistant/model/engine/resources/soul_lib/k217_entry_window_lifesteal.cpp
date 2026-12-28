 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990724000;    
constexpr int kEnterKeyBase = 990725000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult k217_278_enter_record(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 278)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kEnterKeyBase + owner] = ctx->roundCount;    
    return EffectResult::kOk;
}

EffectResult k217_278_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 278, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->heal_amount) {
                return;
            }
            if (ev.actor != owner || ev.target == owner || ev.amount <= 0) {
                return;    
            }
            const auto it = wctx->plugin_storage.find(kEnterKeyBase + owner);
            if (it == wctx->plugin_storage.end()
                || wctx->roundCount - std::any_cast<int>(it->second) >= 3) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 278)) {
                return;
            }
            (void)g_core->heal_amount(wctx, owner, ev.amount * 30 / 100);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(278, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k217_278_enter_record),
                   SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k217_278_arm,
                              false,  true)});
