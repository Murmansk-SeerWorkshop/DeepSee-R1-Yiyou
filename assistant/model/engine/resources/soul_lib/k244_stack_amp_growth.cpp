 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 842;

struct K244Runtime {
    int stacks = 0;    
};

struct K244Row {
    int step = 30;
    int cap = 150;
};

K244Runtime& k244_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K244Runtime{};
    }
    return std::any_cast<K244Runtime&>(storage[kMarkId]);
}

K244Row k244_read_row(BattleContext* ctx, int owner) {
    K244Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.step = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        row.cap = db[1];
    }
    return row;
}

 

EffectResult k244_842_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;    
    }
    const K244Row row = k244_read_row(ctx, owner);
    const int stacks = k244_runtime(ctx, owner).stacks;
    const int amp = row.step * stacks;
    ctx->ws.damage_add_pct[owner] += amp > row.cap ? row.cap : amp;
    return EffectResult::kOk;
}

 

EffectResult k244_842_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId) || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    ++k244_runtime(ctx, owner).stacks;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k244_842_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k244_842_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
