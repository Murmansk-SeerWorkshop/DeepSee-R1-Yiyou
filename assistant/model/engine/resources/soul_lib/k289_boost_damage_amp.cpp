 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 659;
constexpr int kAmpPctFallback = 20;
constexpr int k659RuntimeKey = 990289000;

struct AmpRuntime {
    int armed_epoch = -1;
    int written = 0;   
};

AmpRuntime* runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).on_stage_storage;
    const auto it = storage.find(k659RuntimeKey);
    return it == storage.end() ? nullptr : std::any_cast<AmpRuntime>(&it->second);
}

int live_amp_pct(BattleContext* ctx, int owner) {
    const auto& db = ctx->getPet(owner).soulMark.args.owned_int_args;
     
    return db.size() > 1 ? db[1] : kAmpPctFallback;
}

bool self_has_boost(const BattleContext* ctx, int owner) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            return true;
        }
    }
    return false;
}

EffectResult k289_659_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (ctx->on_stage[owner] < 0 || ctx->on_stage[owner] > 5
        || a.host_slot != ctx->on_stage[owner]
        || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->getPet(owner).on_stage_storage;
    const auto [it, inserted] = storage.try_emplace(k659RuntimeKey, AmpRuntime{});
    (void)inserted;
    auto* state = std::any_cast<AmpRuntime>(&it->second);
    if (!state || state->armed_epoch == ctx->pipeline_valid_id[owner]) {
        return EffectResult::kOk;   
    }
    *state = AmpRuntime{ctx->pipeline_valid_id[owner], 0};

    ctx->register_damage_effect(
        DamagePhase::GUARD_DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& damage = c->resolvedDamage;
            if (damage.attackerId != owner || !damage.isRed || damage.final <= 0
                || !onstage_has_soul_mark(c, owner, kMarkId)
                || !self_has_boost(c, owner)) {
                return;
            }
            auto* state = runtime(c, owner);
            const int pct = live_amp_pct(c, owner);
            if (!state || pct <= 0) {
                return;
            }
            c->ws.damage_add_pct[owner] += static_cast<float>(pct);
            state->written = pct;
        }, EffectScope::ON_STAGE);
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->resolvedDamage.attackerId != owner) {
                return;
            }
            auto* state = runtime(c, owner);
            if (state && state->written != 0) {
                c->ws.damage_add_pct[owner] -= static_cast<float>(state->written);
                state->written = 0;
            }
        }, EffectScope::ON_STAGE);
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k289_659_arm,
                         false,  true, SoulScope::STAGE,
                         false)});
