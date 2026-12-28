 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <vector>

namespace {

 
 
int j12_bucket_acting_side(const BattleContext* ctx) {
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

 
 
bool j12_gate_pass(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 2) {
        return false;
    }
    const int me = a.int_args[0];
    if (me < 0 || me > 1 || j12_bucket_acting_side(c) != me) {
        return false;
    }
    return c->getPet(1 - me).hp > 0;
}

 
 
void j12_arm_defeat_gate(BattleContext* ctx, int effect_id, int self,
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

 
EffectResult j12_964_double_boosts(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_change || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = c->ability_levels[self][i];
        if (lv > 0) {
            (void)g_core->stat_change(c, self, i, lv);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult j12_719_anomaly(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->apply_anomaly_checked || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int chance = a.int_args[2];
    const int anomaly = a.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || chance <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                        self, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult j12_920_amp_window(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int pct = a.int_args[2];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
     
    register_next_rounds_effect(c, State::BATTLE_ROUND_START, self, 920,  1,
                                {self, 1 - self, pct}, &effect_set_damage_amp);
    return EffectResult::kOk;
}

 
EffectResult j12_956_postskill_fixed_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->fixed_damage || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
     
    if (a.int_count < 4 || c->roundCount != a.int_args[3]) return EffectResult::kOk;
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int amount = a.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
     
     
    if (j12_bucket_acting_side(c) != self || !used_skill_this_round(c, self)) {
        return EffectResult::kOk;
    }
    if (c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
     
    const int dmg = is_predator(c, self) ? amount * 2 : amount;
    (void)g_core->fixed_damage(c, opp, dmg);
    return EffectResult::kOk;
}

 
 
 
 
constexpr int kNode956Fixed = 990095601;

 
 
EffectResult j12_956_postskill_arm(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int amount = a.int_args[2];
    if (self < 0 || self > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{self, 1 - self, amount, c->roundCount + 1};
     
    const int key = kNode956Fixed + (c->roundCount & 1);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(c, st, self, key,  1, payload,
                                    &j12_956_postskill_fixed_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult j12_964_probe(BattleContext* c, const EffectArgs& a) {
    if (!j12_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    return j12_964_double_boosts(c, a);
}

EffectResult j12_719_probe(BattleContext* c, const EffectArgs& a) {
    if (!j12_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    return j12_719_anomaly(c, a);
}

EffectResult j12_920_probe(BattleContext* c, const EffectArgs& a) {
    if (!j12_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    return j12_920_amp_window(c, a);
}

EffectResult j12_956_probe(BattleContext* c, const EffectArgs& a) {
    if (!j12_gate_pass(c, a)) {
        return EffectResult::kOk;
    }
    return j12_956_postskill_arm(c, a);
}

}   

 
EffectResult effect_964_defeat_double_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 964, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 964, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 964, args, "owner 越界");
    j12_arm_defeat_gate(ctx, 964, self, {self, 1 - self}, &j12_964_probe);
    return EffectResult::kOk;
}

 
EffectResult effect_719_defeat_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 719, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 719, args,
                     "布局=[owner,target,chance,anomaly]");
    const int self = args.int_args[0];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 719, args, "owner 越界");
    EFFECT_ARG_GUARD(chance > 0, 719, args, "需要 chance>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 719, args,
                     "异常码越界（官方全集 ≤43）");
    j12_arm_defeat_gate(ctx, 719, self, {self, 1 - self, chance, anomaly},
                        &j12_719_probe);
    return EffectResult::kOk;
}

 
EffectResult effect_920_defeat_amp_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 920, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 920, args,
                     "布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 920, args, "owner 越界");
    EFFECT_ARG_GUARD(pct > 0, 920, args, "需要 pct>0");
    j12_arm_defeat_gate(ctx, 920, self, {self, 1 - self, pct}, &j12_920_probe);
    return EffectResult::kOk;
}

 
EffectResult effect_956_defeat_postskill_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 956, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 956, args,
                     "布局=[owner,target,amount]");
    const int self = args.int_args[0];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 956, args, "owner 越界");
    EFFECT_ARG_GUARD(amount > 0, 956, args, "需要 amount>0");
    j12_arm_defeat_gate(ctx, 956, self, {self, 1 - self, amount}, &j12_956_probe);
    return EffectResult::kOk;
}

SKILL_EFFECT(964, effect_964_defeat_double_boosts)
SKILL_EFFECT(719, effect_719_defeat_anomaly)
SKILL_EFFECT(920, effect_920_defeat_amp_window)
SKILL_EFFECT(956, effect_956_defeat_postskill_fixed)
