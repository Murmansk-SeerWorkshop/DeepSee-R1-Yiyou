 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "ade_fa7053b3_heal.h"
#include "limited_skill.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace {

 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
void register_after_action_window_on(BattleContext* ctx, int bucket_owner, int effect_id,
                                     int rounds, const std::vector<int>& ints, EffectFn fn) {
    if (!ctx || bucket_owner < 0 || bucket_owner > 1 || rounds <= 0 || !fn) {
        return;
    }
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, bucket_owner, rounds, EffectArgs(ints), fn);
        auto ce = std::make_unique<ContinuousEffect>(e, st, bucket_owner, rounds,
                                                     ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, bucket_owner, std::move(ce));
    }
}

 
EffectResult effect_703_opp_status_punish(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 703, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 703, args, "需要 [owner,target,rounds,denom]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 703, args,
                     "owner/target 越界");
    if (rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 703, EventType::EVENT_SKILL_USED, rounds,
        [owner, opp, denom](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != opp || !ev.used_attribute || c->getPet(opp).hp <= 0) return;
            g_core->deal_pink_damage(c, opp, max_hp_of(c, opp) / denom,
                                     DamageKind::PERCENT_VALUE, owner);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_417_lifesteal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
     
    const auto& hit = ctx->resolvedDamage;
    if (hit.attackerId != owner || hit.final <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, hit.final * pct / 100);
    return EffectResult::kOk;
}

EffectResult effect_417_lifesteal_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 417, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 417, args, "需要 [owner,target,rounds,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 417, args,
                     "owner/target 越界");
    if (rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    register_after_action_window_on(ctx, owner, 417, rounds, {owner, opp, pct},
                                    &effect_417_lifesteal_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1449_heal_block(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(args.int_count >= 4 && args.int_args[2] > 0 && args.int_args[3] > 0,
                     1449, args, "缺封疗回合或反噬分母");
    skill_heal::block(ctx, args.int_args[0], 1449, args.int_args[2], args.int_args[3]);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(703, effect_703_opp_status_punish);
SKILL_EFFECT(417, effect_417_lifesteal_window);
SKILL_EFFECT(1449, effect_1449_heal_block);
