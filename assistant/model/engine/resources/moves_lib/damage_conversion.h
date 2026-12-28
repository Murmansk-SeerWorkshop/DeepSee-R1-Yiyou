#pragma once
#include "common.h"

 
 
namespace damage_conversion {
inline void install(BattleContext* ctx, int owner, int start, int rounds,
                    int counter = 0, int charges = 0, bool attacks_only = false) {
    if (counter) {
        auto& state = ctx->getPet(owner).on_stage_storage;
        auto [it, inserted] = state.insert_or_assign(counter, charges);
        if (!inserted) return;   
    }
    const int epoch = ctx->round_effect_valid_id[owner];
    ctx->register_damage_effect(DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [owner, start, rounds, counter, epoch, attacks_only](BattleContext* c, int) {
            auto& hit = c->resolvedDamage;
            if (hit.defenderId != owner || !hit.isRed || hit.final <= 0 || hit.isDirect
                || c->roundCount < start) return;
             
            if (attacks_only && hit.skip_routine_block) return;
            if (counter) {
                auto& storage = c->getPet(owner).on_stage_storage;
                auto it = storage.find(counter);
                if (it == storage.end()) return;
                auto* left = std::any_cast<int>(&it->second);
                if (!left || *left <= 0) return;
                --*left;
            } else if (c->roundCount >= start + rounds || c->round_effect_valid_id[owner] != epoch) {
                return;
            }
            const int amount = hit.final;
            hit.final = 0;
            g_core->heal_amount(c, owner, amount);
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
}
 
inline void install_rounds(BattleContext* ctx, int owner, int id, int start, int rounds, bool attacks_only = false) {
    Effect marker(id, 0, owner, rounds, EffectArgs(std::vector<int>{owner}),
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    auto entry = std::make_unique<ContinuousEffect>(marker, State::BATTLE_ROUND_START, owner, rounds, start);
    entry->source_id_ = id;
    ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(entry));
    install(ctx, owner, start, rounds, 0, 0, attacks_only);
}
}
