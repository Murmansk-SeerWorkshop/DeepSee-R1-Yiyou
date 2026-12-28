 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
int j109_bucket_acting_side(const BattleContext* ctx) {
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

 
 
EffectResult j109_drain_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->drain_hp || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int denom = a.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    if (c->roundCount <= a.int_args[4]) {
        return EffectResult::kOk;    
    }
    if (j109_bucket_acting_side(c) != self || !executed_skill_this_round(c, self)
        || !executed_skill_is_attack(c, self)) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp(c, self, opp, denom);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_944_foeattack_def_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 944, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 944, args,
                     "944 布局=[owner,target,rounds,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     944, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 944, args, "需要 回合/pct > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 944, EventType::EVENT_SKILL_USED, rounds,
        [owner, opp, pct](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != opp || ev.used_attribute) return;
            const auto& panel = c->getPet(owner).numericalBase;
            const int defenses = panel[NumericalPropertyIndex::DEFENSE]
                               + panel[NumericalPropertyIndex::SPECIAL_DEFENSE];
            const int pink = defenses * pct / 100;
            if (pink > 0) g_core->deal_pink_damage(c, opp, pink, DamageKind::PERCENT_VALUE, owner);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_924_attack_drain_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 924, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 924, args,
                     "924 布局=[owner,target,rounds,denom]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     924, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 924, args, "需要 回合/分母 > 0");
    std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    payload.push_back(ctx->roundCount);    
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(ctx, st, owner, 924, rounds, payload,
                                    &j109_drain_tick);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(944, effect_944_foeattack_def_pink)
SKILL_EFFECT(924, effect_924_attack_drain_window)
