 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

 
int j94_bucket_acting_side(const BattleContext* ctx) {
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

 
bool j94_gate_pass(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 2) {
        return false;
    }
    const int me = a.int_args[0];
    if (me < 0 || me > 1 || j94_bucket_acting_side(c) != me) {
        return false;
    }
    return c->getPet(1 - me).hp <= 0;
}

 
EffectResult j94_1286_probe(BattleContext* c, const EffectArgs& a) {
    if (!j94_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (!g_core || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
    (void)g_core->pp_restore(c, self,  999,  false);
    return EffectResult::kOk;
}

 
void j94_arm_gate(BattleContext* ctx, int effect_id, int self, std::vector<int> payload,
                  EffectFn probe) {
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

 
 
EffectResult effect_1286_defeat_restore_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1286, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1286, args,
                     "1286 布局=[owner,target]（零参补位）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1286, args, "owner 越界");
    j94_arm_gate(ctx, 1286, owner,
                 std::vector<int>(args.int_args, args.int_args + args.int_count),
                 &j94_1286_probe);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1272_shield_value_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1272, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1272, args,
                     "1272 布局=[owner,target]（零参补位）");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1 && self != target,
                     1272, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int total = ctx->getPet(self).shield_bank_.total();
    if (total <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(ctx, target, total);
    return EffectResult::kOk;
}

SKILL_EFFECT(1286, effect_1286_defeat_restore_pp)
SKILL_EFFECT(1272, effect_1272_shield_value_fixed)
