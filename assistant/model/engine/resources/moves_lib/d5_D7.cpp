 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>
#include <vector>

namespace {

 
inline void register_once_this_round(BattleContext* ctx, State trigger, int owner,
                                     int effect_id, std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || !fn) {
        return;
    }
    Effect e(effect_id, 0, owner,  1, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner,  1,
                                                 ctx->roundCount);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
}

inline void register_after_action_bridge(BattleContext* ctx, int owner, int effect_id,
                                         std::vector<int> ints, EffectFn fn) {
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_once_this_round(ctx, st, owner, effect_id, ints, fn);
    }
}

 
EffectResult effect_1049_kill_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int up = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || up <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp > 0) {
        return EffectResult::kOk;    
    }
    all_stats_up(ctx, self, up);
    return EffectResult::kOk;
}

EffectResult effect_1049_kill_all_stats_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int up = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || up <= 0) {
        return EffectResult::kOk;
    }
    register_after_action_bridge(ctx, self, 1049, {self, opp, up},
                                 &effect_1049_kill_bridge);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1091_grant_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(self, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         1091,  false, EffectScope::ON_STAGE,
                         0,  1091,
                         ImmunityTier::Modern);
    ctx->rule_center_.grant_reflect(self,  -1,  1091,
                                     self,  rounds);
    return EffectResult::kOk;
}

EffectResult effect_1091_undeathed_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1091,
                                 1, {self, opp, rounds},
                                &effect_1091_grant_tick);
    return EffectResult::kOk;
}

EffectResult effect_1091_undeathed_anomaly_reflect(BattleContext* ctx,
                                                   const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_after_action_bridge(ctx, self, 1091, {self, opp, rounds},
                                 &effect_1091_undeathed_bridge);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1049, effect_1049_kill_all_stats_up);
SKILL_EFFECT(1091, effect_1091_undeathed_anomaly_reflect);
