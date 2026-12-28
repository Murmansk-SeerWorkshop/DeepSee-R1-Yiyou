 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <vector>

namespace {

constexpr int k784GateBase = 991784100;     
constexpr int k784MovedBase = 991784200;    
 
 
 
 
constexpr int k1253GateBase = 1321318508;     
constexpr int k1253DoubledBase = 1321318608;  

 
int j307_bucket_acting_side(const BattleContext* ctx) {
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

void j307_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
bool j307_kill_gate(BattleContext* ctx, const EffectArgs& args, int self) {
    if (j307_bucket_acting_side(ctx) != self) {
        return false;
    }
    return ctx->getPet(1 - self).hp <= 0;
}

 
EffectResult j307_784_transfer(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->transfer_stat_boosts || !args.int_args ||
        args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    int before = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            before += ctx->ability_levels[opp][i];
        }
    }
    (void)g_core->transfer_stat_boosts(ctx, opp, self);
    j307_set_storage(ctx, k784MovedBase + self * 2, before);
    return EffectResult::kOk;
}

 
EffectResult j307_784_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (!j307_kill_gate(ctx, args, self)) {
        j307_set_storage(ctx, k784GateBase + self * 2, 0);
        return EffectResult::kOk;    
    }
    j307_set_storage(ctx, k784GateBase + self * 2, 1);
    return j307_784_transfer(ctx, args);
}

 
EffectResult j307_1253_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->stat_change || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    int doubled = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[self][i];
        if (lv > 0) {
            (void)g_core->stat_change(ctx, self, i, lv);
            ++doubled;
        }
    }
    j307_set_storage(ctx, k1253DoubledBase + self * 2, doubled);
    return EffectResult::kOk;
}

 
EffectResult j307_1253_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (!j307_kill_gate(ctx, args, self)) {
        j307_set_storage(ctx, k1253GateBase + self * 2, 0);
        return EffectResult::kOk;    
    }
    j307_set_storage(ctx, k1253GateBase + self * 2, 1);
    return j307_1253_double(ctx, args);
}

 
void j307_arm_kill_gate(BattleContext* ctx, int effect_id, int self,
                         std::vector<int> payload, EffectFn probe) {
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, self, -1, EffectArgs(payload), probe);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
}

}   

 
 
EffectResult effect_784_kill_transfer_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 784, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 784, args,
                     "784 布局=[owner,target]（args_num=0）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 784,
                     args, "需要 owner/target ∈ {0,1}");
    j307_arm_kill_gate(ctx, 784, self, {self, opp}, &j307_784_probe);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1253_kill_double_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1253, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1253, args,
                     "1253 布局=[owner,target]（args_num=0）");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1253,
                     args, "需要 owner/target ∈ {0,1}");
    j307_arm_kill_gate(ctx, 1253, self, {self, opp}, &j307_1253_probe);
    return EffectResult::kOk;
}

SKILL_EFFECT(784, effect_784_kill_transfer_boosts)
SKILL_EFFECT(1253, effect_1253_kill_double_boosts)
