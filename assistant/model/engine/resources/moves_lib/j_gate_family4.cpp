 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
int j38_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j38_1107_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_drop || !a.int_args || a.int_count < 6) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int pct_up = a.int_args[2];
    const int up = a.int_args[3];
    const int pct_down = a.int_args[4];
    const int down = a.int_args[5];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (j38_bucket_acting_side(c) != self || c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    constexpr int kSelfBoost = 0, kOpponentDrop = 1;   
    if (roll_skill_percent(*c, 1107, kSelfBoost, self, self, pct_up)) {
        all_stats_up(c, self, up);
    }
    if (roll_skill_percent(*c, 1107, kOpponentDrop, self, opp, pct_down)) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            (void)g_core->stat_drop(c, opp, i, down, self);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1107_gate_dual_prob(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1107, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1107, args,
                     "布局=[owner,target,pct1,up,pct2,down]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1107, args, "owner 越界");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[4] > 0
                         && args.int_args[5] > 0, 1107, args, "需要 四参数 > 0");
    const std::vector<int> payload(args.int_args, args.int_args + 6);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1107, 0, self, -1, EffectArgs(payload), &j38_1107_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1107;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult j38_678_boost_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_change || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int slot = a.int_args[2];
    const int per = a.int_args[3];
    if (self < 0 || self > 1 || slot < 0 || slot >= BattleContext::kAbilityLevelSlotCount
        || per <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_change(c, self, slot, per);
    return EffectResult::kOk;
}

 
 
EffectResult j38_678_gate_arm(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_change || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1 || j38_bucket_acting_side(c) != self) {
        return EffectResult::kOk;
    }
    if (c->getPet(1 - self).hp <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(c, State::BATTLE_ROUND_START, self, 678, a.int_args[2],
                                {self, 1 - self, a.int_args[3], a.int_args[4]},
                                &j38_678_boost_tick);
    return EffectResult::kOk;
}

EffectResult effect_678_gate_roundly_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 678, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 678, args,
                     "布局=[owner,target,rounds,slot,per]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 678, args, "owner 越界");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[4] > 0, 678, args,
                     "需要 rounds>0 && per>0");
    EFFECT_ARG_GUARD(args.int_args[3] >= 0
                         && args.int_args[3] < BattleContext::kAbilityLevelSlotCount,
                     678, args, "槽位越界");
    const std::vector<int> payload(args.int_args, args.int_args + 5);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(678, 0, self, -1, EffectArgs(payload), &j38_678_gate_arm);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 678;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult j38_669_preempt_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    c->ws.preemptive_level[self] += 1;
    return EffectResult::kOk;
}

 
EffectResult j38_669_gate_arm(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1 || j38_bucket_acting_side(c) != self) {
        return EffectResult::kOk;
    }
    if (c->getPet(1 - self).hp > 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(c, State::BATTLE_FIRST_MOVE_RIGHT, self, 669,
                                 1, {self, 1 - self},
                                &j38_669_preempt_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_669_kill_preempt_next(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 669, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 669, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 669, args, "owner 越界");
    const std::vector<int> payload{self, 1 - self};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(669, 0, self, -1, EffectArgs(payload), &j38_669_gate_arm);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 669;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1107, effect_1107_gate_dual_prob)
SKILL_EFFECT(678, effect_678_gate_roundly_boost)
SKILL_EFFECT(669, effect_669_kill_preempt_next)
