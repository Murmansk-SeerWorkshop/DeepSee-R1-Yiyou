 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "late_defeat_seal_116A.h"

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

 
int j56_bucket_acting_side(const BattleContext* ctx) {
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

 
bool j56_gate_pass(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 2) {
        return false;
    }
    const int me = a.int_args[0];
    if (me < 0 || me > 1 || j56_bucket_acting_side(c) != me) {
        return false;
    }
    return c->getPet(1 - me).hp <= 0;
}

 
 
void j56_arm_defeat_gate(BattleContext* ctx, int effect_id, int self,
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

 
EffectResult j56_650_sixslot_up(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_change || !a.int_args || a.int_count < 8) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = a.int_args[2 + i];
        if (delta != 0) {
            (void)g_core->stat_change(c, self, kStatMap[i], delta);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult j56_1719_amp_arm(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int rounds = a.int_args[2];
    const int pct = a.int_args[3];
    const int crit_pct = a.int_args[4];
    if (self < 0 || self > 1 || rounds <= 0 || pct <= 0 || crit_pct < 0) {
        return EffectResult::kOk;
    }
    const int total = pct + (c->crit_happened[self] ? crit_pct : 0);
     
    register_next_rounds_effect(c, State::BATTLE_ROUND_START, self, 1719, rounds,
                                {self, 1 - self, total}, &effect_set_damage_amp);
    return EffectResult::kOk;
}

 
EffectResult j56_650_probe(BattleContext* c, const EffectArgs& a) {
    if (!j56_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    return j56_650_sixslot_up(c, a);
}

EffectResult j56_1719_probe(BattleContext* c, const EffectArgs& a) {
    if (!j56_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    return j56_1719_amp_arm(c, a);
}

}   

 
 
EffectResult effect_650_defeat_sixslot_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 650, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 650, args,
                     "650 布局=[owner,target,六槽×6]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     650, args, "需要 owner/target ∈ {0,1}");
    j56_arm_defeat_gate(ctx, 650, owner,
                        std::vector<int>(args.int_args, args.int_args + args.int_count),
                        &j56_650_probe);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1719_defeat_amp_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1719, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1719, args,
                     "1719 布局=[owner,target,rounds,pct,crit_pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1719, args, "需要 owner/target ∈ {0,1}");
    j56_arm_defeat_gate(ctx, 1719, owner,
                        std::vector<int>(args.int_args, args.int_args + args.int_count),
                        &j56_1719_probe);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1090_defeat_attack_null(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1090, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1090, args,
                     "1090 布局=[owner,target,rounds]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1090, args, "需要 owner/target ∈ {0,1}");
    late_defeat_seal::arm(ctx, owner, 1090, args.int_args[2]);
    return EffectResult::kOk;
}

SKILL_EFFECT(650, effect_650_defeat_sixslot_up)
SKILL_EFFECT(1719, effect_1719_defeat_amp_window)
SKILL_EFFECT(1090, effect_1090_defeat_attack_null)
