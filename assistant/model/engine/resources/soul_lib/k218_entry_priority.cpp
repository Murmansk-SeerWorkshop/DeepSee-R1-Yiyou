 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 277;

struct K218Runtime {
    int entry_round = -1;
};

K218Runtime& k218_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K218Runtime{};
    }
    return std::any_cast<K218Runtime&>(storage[kMarkId]);
}

 
EffectResult k218_277_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    K218Runtime& rt = k218_runtime(ctx, a.owner);
    rt.entry_round = ctx->roundCount;
    return EffectResult::kOk;
}

 
EffectResult k218_277_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K218Runtime& rt = k218_runtime(ctx, owner);
    if (rt.entry_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += 1;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k218_277_enter),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k218_277_move_right)});
