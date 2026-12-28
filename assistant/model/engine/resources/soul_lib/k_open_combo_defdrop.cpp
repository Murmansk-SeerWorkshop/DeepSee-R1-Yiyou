 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990701000;    
constexpr int kWindowRounds = 2;            
constexpr int kDefSlot = 2;                 
constexpr int kDropAmount = 1;              

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
bool self_attack_skill_event(BattleContext* ctx, int owner, const BattleEvent& ev, int mark_id) {
    if (ev.actor != owner || ev.used_attribute) {
        return false;
    }
    return onstage_has_soul_mark(ctx, owner, mark_id);
}

 

EffectResult soulmark_263_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, 263, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !self_attack_skill_event(wctx, owner, ev, 263)) {
                return;
            }
            if (wctx->roundCount + 1 > kWindowRounds) {
                return;    
                           
            }
            if (g_core && g_core->stat_drop) {
                (void)g_core->stat_drop(wctx, wctx->opponent(owner), kDefSlot, kDropAmount,
                                        owner);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(263, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_263_arm,
                     false,  true)});
