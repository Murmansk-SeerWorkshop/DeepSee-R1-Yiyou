 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <array>

namespace {

constexpr int kMarkId = 338;

struct K222Runtime {
    int snapshot_round = -1;
    std::array<int, BattleContext::kAbilityLevelSlotCount> slots{};
};

K222Runtime& k222_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K222Runtime{};
    }
    return std::any_cast<K222Runtime&>(storage[kMarkId]);
}

 
EffectResult k222_338_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    K222Runtime& rt = k222_runtime(ctx, owner);
    rt.snapshot_round = ctx->roundCount;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        rt.slots[i] = ctx->ability_levels[opp][i];
    }
    return EffectResult::kOk;
}

 
EffectResult k222_338_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K222Runtime& rt = k222_runtime(ctx, owner);
    if (rt.snapshot_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const int opp = ctx->opponent(owner);
    bool changed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount && !changed; ++i) {
        changed = rt.slots[i] != ctx->ability_levels[opp][i];
    }
    if (!changed) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    (void)g_core->heal_amount(ctx, owner, resolve_pet_max_hp(self) / 6);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::BATTLE_ROUND_START, &k222_338_round_start),
                       SOUL_NODE(State::BATTLE_ROUND_END, &k222_338_round_end)});
