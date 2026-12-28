 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kWiredKeyBase = 990715000;    
constexpr int kHitKeyBase = 990716000;      

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult k198_281_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 281, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.amount <= 0) {
                return;    
            }
            wctx->plugin_storage[kHitKeyBase + owner] = wctx->roundCount;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult k198_281_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 281)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kHitKeyBase + owner);
    if (it != ctx->plugin_storage.end()
        && std::any_cast<int>(it->second) == ctx->roundCount) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, 100);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(281, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k198_281_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k198_281_round_end)});
