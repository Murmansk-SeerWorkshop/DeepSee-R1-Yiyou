 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../monika_runtime.h"

#include <memory>
#include <vector>

namespace {

 
int count_boost_kinds(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
EffectResult effect_1152_no_boost_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (count_boost_kinds(ctx, owner) > 0) {
        return EffectResult::kOk;    
    }
    return effect_set_damage_amp(ctx, args);    
}

 
EffectResult effect_1386_round_end_loss(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int loss = args.int_args[1];
    if (self < 0 || self > 1 || loss <= 0) {
        return EffectResult::kOk;
    }
    const int nz = moni_pub_get(ctx->plugin_storage, kMoniPubNz + self);
    moni_pub_set(ctx->plugin_storage, kMoniPubNz + self, nz > loss ? nz - loss : 0);
    return EffectResult::kOk;
}

EffectResult effect_1386_kill_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int loss = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || loss <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp > 0) {
        return EffectResult::kOk;    
    }
     
     
     
     
    Effect e(1386, 0, self, 1, EffectArgs(std::vector<int>{self, loss}),
             &effect_1386_round_end_loss);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OLD_ROUND_END_1, self,
                                                  1, ctx->roundCount);
    ce->source_id_ = 1386;
    ctx->register_skill_effect(State::BATTLE_OLD_ROUND_END_1, self, std::move(ce));
    return EffectResult::kOk;
}

EffectResult effect_1386_lose_blessing_on_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int loss = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || loss <= 0) {
        return EffectResult::kOk;
    }
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1386, 0, self, 1, EffectArgs(std::vector<int>{self, opp, loss}),
                 &effect_1386_kill_bridge);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1386;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1152, effect_1152_no_boost_amp);
SKILL_EFFECT(1386, effect_1386_lose_blessing_on_kill);
