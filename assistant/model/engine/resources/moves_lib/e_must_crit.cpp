 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <memory>
#include <vector>

namespace {

 
EffectResult must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 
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

 
 
EffectResult effect_475_bridge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->resolvedDamage.final >= threshold) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 475, rounds,
                                {owner, 1 - owner}, &must_crit_tick);
    return EffectResult::kOk;
}

EffectResult effect_475_low_damage_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 475, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 475, args, "需要 [owner,target,threshold,rounds]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 475, args,
                     "owner/target 越界");
     
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_once_this_round(ctx, st, owner, 475,
                                 {owner, target, args.int_args[2], args.int_args[3]},
                                 &effect_475_bridge_tick);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1180_drain_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1180, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1180, args, "需要 [owner,target,rounds]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1180, args,
                     "owner/target 越界");
    if (rounds <= 0 || !g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  target,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1180, rounds,
                                {owner, 1 - owner}, &must_crit_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(475, effect_475_low_damage_must_crit);
SKILL_EFFECT(1180, effect_1180_drain_must_crit);
