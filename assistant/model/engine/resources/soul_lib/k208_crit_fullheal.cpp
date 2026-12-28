 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 322;

struct K208Runtime {
    bool watcher_armed = false;
};

K208Runtime& k208_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K208Runtime{};
    }
    return std::any_cast<K208Runtime&>(storage[kMarkId]);
}

EffectResult k208_322_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K208Runtime& rt = k208_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->heal_amount) {
                return;
            }
            const int opp = wctx->opponent(owner);
            if (ev.target != opp || ev.actor != owner || ev.amount <= 0) {
                return;
            }
            if (!wctx->crit_happened[owner]) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            ElfPet& self = wctx->getPet(owner);
            const int deficit = resolve_pet_max_hp(self) - self.hp;
            if (deficit > 0) {
                (void)g_core->heal_amount(wctx, owner, deficit);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k208_322_arm,
                         false,  true)});
