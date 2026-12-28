 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kEnterKeyBase = 990722000;    

 

EffectResult k215_276_enter_record(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 276)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kEnterKeyBase + owner] = ctx->roundCount;    
    return EffectResult::kOk;
}

EffectResult k215_276_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->clear_stat_boosts) {
                return;
            }
            if (ev.target != owner || ev.amount <= 0) {
                return;
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            const auto it = wctx->plugin_storage.find(kEnterKeyBase + owner);
            if (it == wctx->plugin_storage.end()) {
                return;
            }
            if (wctx->roundCount - std::any_cast<int>(it->second) >= 3) {
                return;    
            }
            (void)g_core->clear_stat_boosts(wctx, ev.actor);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 276);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(276, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k215_276_enter_record),
                   SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k215_276_arm,
                              false,  false)});
