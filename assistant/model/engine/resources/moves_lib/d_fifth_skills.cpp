 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include "../curse_stack.h"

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

 
 
 

 
EffectResult effect_2295_kill_flush(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->force_hp_to_zero) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int arm_round = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || arm_round != ctx->roundCount || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    ElfPet& target = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (target.hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->force_hp_to_zero(ctx, opp, owner);
    return EffectResult::kOk;
}

EffectResult effect_2295_abolish_heal_pp_curse(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }

     
    const int slot = ctx->executing_skill_slot(owner);
    if (slot < 0 || slot >= static_cast<int>(ctx->getPet(owner).skills.size())) {
        return EffectResult::kOk;
    }
    Skills& self_skill = ctx->getPet(owner).skills[static_cast<std::size_t>(slot)];
    self_skill.is_locked = true;

     
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, target, max_hp_of(ctx, target));
    }

     
    int consumed = 0;
    if (self_skill.pp > 0) {    
        consumed = self_skill.pp;
        self_skill.pp = 0;
    }
    if (consumed > 0) {
        ensure_curse_wiring(ctx, g_core);    
        add_curse_stacks_slot(ctx, owner, ctx->on_stage[owner], consumed);
    }

     
    const int stacks = get_curse_stacks_slot(ctx, owner, ctx->on_stage[owner]);
    if (stacks <= 5) {
        return EffectResult::kOk;
    }
     
    const int arm_round = ctx->roundCount;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::AMP,
        [owner, target, arm_round](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || c->roundCount != arm_round) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final < 0) {
                return;
            }
            int sum = 0;
            for (int i = 0; i < 6; ++i) {
                if (c->is_vanished(target, i)) {
                    continue;    
                }
                sum += c->seerRobot[target].elfPets[i].numericalBase[NumericalPropertyIndex::HP];
            }
            if (d.final < sum) {
                d.final = sum;
            }
        });
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2295, 0, owner, -1, EffectArgs(std::vector<int>{owner, target, arm_round}),
                 &effect_2295_kill_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 2295;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_698_on_switch(BattleContext* ctx, const EffectArgs& args) {
    const auto* p = args.int_args;
    if (p && args.int_count >= 4 && g_core && g_core->apply_anomaly_checked)
        g_core->apply_anomaly_checked(ctx, p[1], p[3], random_anomaly_duration(), p[0], p[2],
                                      ChanceSource::Skill);
    return EffectResult::kOk;
}

EffectResult effect_698_defeat_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int foe = 1 - self;
    const int foe_slot = ctx->on_stage[foe];
    if (ctx->seerRobot[foe].elfPets[foe_slot].hp > 0
        || ctx->last_damage_actor[foe][foe_slot] != self) {
        return EffectResult::kOk;    
    }
    constexpr auto phase = State::OPERATION_ENTER_EXIT_STAGE;
    Effect e(698, 0, foe, -1, args, &effect_698_on_switch);
    auto ce = std::make_unique<ContinuousEffect>(e, phase, foe, -1, ctx->roundCount);
    ce->source_id_ = 698;
    ce->scope_ = EffectScope::TEAM;
    ce->once_ = true;
    ctx->passive_effects.register_effect(phase, foe, std::move(ce), ctx->round_effect_valid_id[foe]);
    return EffectResult::kOk;
}

EffectResult effect_698_defeat_next_curse(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (self < 0 || self > 1 || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
    {
        Effect e(698, 0, self, 1, EffectArgs(std::vector<int>{self, 1 - self, chance, anomaly}),
                 &effect_698_defeat_probe);
        auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                                     self, 1, ctx->roundCount);
        ce->source_id_ = 698;
        ctx->register_skill_effect(State::BATTLE_OPPONENT_DEFEAT_STATUS, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2295, effect_2295_abolish_heal_pp_curse)
SKILL_EFFECT(698, effect_698_defeat_next_curse)
