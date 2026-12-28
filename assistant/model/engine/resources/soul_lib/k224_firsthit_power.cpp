 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 257;

struct K224Runtime {
    int entry_round = -1;
};

K224Runtime& k224_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K224Runtime{};
    }
    return std::any_cast<K224Runtime&>(storage[kMarkId]);
}

EffectResult k224_257_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    k224_runtime(ctx, a.owner).entry_round = ctx->roundCount;
    return EffectResult::kOk;
}

 
EffectResult k224_257_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K224Runtime& rt = k224_runtime(ctx, owner);
    if (rt.entry_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    ctx->ws.must_hit_grant[owner] += 1;
    return EffectResult::kOk;
}

 
EffectResult k224_257_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5
        || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;
    }
    const K224Runtime& rt = k224_runtime(ctx, owner);
    if (rt.entry_round != ctx->roundCount) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 115 / 100;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k224_257_enter),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k224_257_move_right),
              SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k224_257_skill_effect),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k224_257_skill_effect)});
