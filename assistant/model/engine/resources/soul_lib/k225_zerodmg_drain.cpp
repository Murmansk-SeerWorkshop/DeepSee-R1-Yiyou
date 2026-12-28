 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

constexpr int kMarkId = 341;

struct K225Runtime {
    bool watcher_armed = false;
    int ledger_round = -1;
    int dealt = 0;
};

K225Runtime& k225_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K225Runtime{};
    }
    return std::any_cast<K225Runtime&>(storage[kMarkId]);
}

EffectResult k225_341_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    K225Runtime& rt = k225_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    const int opp = ctx->opponent(owner);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, opp](BattleContext* wctx, const BattleEvent& ev) {
            if (ev.target != opp || ev.actor != owner || ev.amount <= 0) {
                return;    
            }
            K225Runtime& rt = k225_runtime(wctx, owner);
            if (rt.ledger_round != wctx->roundCount) {
                rt.ledger_round = wctx->roundCount;
                rt.dealt = 0;
            }
            rt.dealt += ev.amount;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult k225_341_round_completion(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    K225Runtime& rt = k225_runtime(ctx, owner);
    const bool damaged_this_round =
        rt.ledger_round == ctx->roundCount && rt.dealt > 0;
    rt.ledger_round = -1;
    rt.dealt = 0;
    if (damaged_this_round) {
        return EffectResult::kOk;    
    }
    const int opp = ctx->opponent(owner);
    ElfPet& foe = ctx->getPet(opp);
    const int drain = resolve_pet_max_hp(foe) / 3;
    (void)absorb_hp::take(ctx, owner, opp, drain, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k225_341_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_COMPLETION,
                        &k225_341_round_completion)});
