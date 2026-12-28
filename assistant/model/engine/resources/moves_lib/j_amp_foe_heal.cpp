 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAmpAuditBase = 991883100;     
constexpr int kHealAuditBase = 991883200;    

void j305_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

int j305_max_hp_of(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
int j305_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j305_1883_round_end_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    const int amount = j305_max_hp_of(ctx->getPet(opp)) / denom;
    if (amount > 0 && g_core && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, opp, amount);
    }
    j305_set_storage(ctx, kHealAuditBase + self, amount);
    return EffectResult::kOk;
}

 
EffectResult j305_1883_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1
        || j305_bucket_acting_side(ctx) != self) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)register_round_effect(ctx, State::BATTLE_ROUND_END, self, 1883,
                                 1, {self, opp, denom},
                                &j305_1883_round_end_heal);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1883_amp_foe_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1883, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1883, args,
                     "1883 布局=[owner,target,pct,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1883,
                     args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(pct >= 0 && denom >= 0, 1883, args, "需要 pct/分母 ≥ 0");
     
    if (pct > 0) {
        ctx->ws.damage_add_pct[self] += pct;
    }
    j305_set_storage(ctx, kAmpAuditBase + self, pct);
    j305_set_storage(ctx, kHealAuditBase + self, 0);
     
    const std::vector<int> payload{self, opp, denom};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1883, 0, self, -1, EffectArgs(payload), &j305_1883_after_action);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1883;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1883, effect_1883_amp_foe_heal)
