 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
int j18_bucket_acting_side(const BattleContext* ctx) {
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

 
constexpr int critLeft = 1900031;
EffectResult j18_1204_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    const int s = args.int_args[0];
    if (any_int_or(ctx->getPet(s).on_stage_storage[critLeft]) > 0)
        ctx->ws.must_crit[s] = true;
    return EffectResult::kOk;
}

EffectResult effect_1204_next_attacks_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1204, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1204, args,
                     "布局=[owner,target,times]");
    const int self = args.int_args[0];
    const int times = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1204, args, "owner 越界");
    EFFECT_ARG_GUARD(times > 0, 1204, args, "需要 times>0");
    ctx->getPet(self).on_stage_storage[critLeft] = times;
    const auto st = State::BATTLE_ROUND_START;
    Effect fx(1204, 0, self, -1, EffectArgs(std::vector<int>{self}), j18_1204_must_crit_tick);
    auto node = std::make_unique<ContinuousEffect>(fx, st, self, -1, ctx->roundCount + 1);
    node->scope_ = EffectScope::ON_STAGE;
    node->source_id_ = 1204;
    ctx->register_skill_effect(st, self, std::move(node));
    limited_skill::watch(ctx, self, 1204, EventType::EVENT_SKILL_USED, WatcherScope::ON_STAGE, 0,
        [self](BattleContext* b, const BattleEvent& e) {
            if (e.actor != self || e.used_attribute) return false;
            auto& left = b->getPet(self).on_stage_storage[critLeft];
            left = any_int_or(left) - 1;
            return any_int_or(left) <= 0;
        });
    return EffectResult::kOk;
}

 
EffectResult j18_1483_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->seal_skill || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int rounds = a.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (j18_bucket_acting_side(c) != self || !c->crit_happened[self]) {
        return EffectResult::kOk;    
    }
     
    (void)g_core->seal_skill(c,  self,  opp,  1483,
                              true,  false,
                              0,  rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

 
EffectResult effect_1483_crit_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1483, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1483, args,
                     "布局=[owner,target,rounds]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1483, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 1483, args, "需要 rounds>0");
     
     
    const std::vector<int> payload{self, 1 - self, rounds};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1483, 0, self, -1, EffectArgs(payload), &j18_1483_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1483;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1204, effect_1204_next_attacks_must_crit)
SKILL_EFFECT(1483, effect_1483_crit_seal_attribute)
