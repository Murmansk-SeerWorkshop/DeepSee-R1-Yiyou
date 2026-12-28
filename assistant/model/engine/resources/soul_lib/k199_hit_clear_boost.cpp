 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 180;

struct K199Runtime {
    bool watcher_armed = false;
};

K199Runtime& k199_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K199Runtime{};
    }
    return std::any_cast<K199Runtime&>(storage[kMarkId]);
}

EffectResult k199_180_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K199Runtime& rt = k199_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->clear_stat_boosts) {
                return;
            }
            if (ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            (void)g_core->clear_stat_boosts(wctx, ev.actor);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k199_180_arm,
                         false,  true)});
