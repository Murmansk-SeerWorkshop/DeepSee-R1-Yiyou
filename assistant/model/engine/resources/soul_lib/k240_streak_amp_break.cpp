 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 776;
constexpr int kWiredKeyBase = 990760500;    

struct K240Runtime {
    bool watcher_armed = false;
    int last_type = -1;    
};

K240Runtime& k240_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K240Runtime{};
    }
    return std::any_cast<K240Runtime&>(storage[kMarkId]);
}

int k240_read_pct(BattleContext* ctx, int owner) {
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return 0;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    return db.size() > 0 ? db[0] : 0;
}

EffectResult k240_776_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K240Runtime& rt = k240_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    const int pct = k240_read_pct(ctx, owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            const int type = ev.used_attribute ? 1 : 0;    
            K240Runtime& rt = k240_runtime(wctx, owner);
            if (rt.last_type == type) {
                if (type == 0 && pct > 0) {
                     
                    wctx->ws.damage_add_pct[owner] += pct;
                } else if (type == 1) {
                     
                    (void)g_core->break_round_effects(wctx, wctx->opponent(owner));
                }
            }
            rt.last_type = type;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k240_776_arm,
                         false,  true, SoulScope::STAGE,
                         true)});
