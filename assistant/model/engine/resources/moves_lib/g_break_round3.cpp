 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_990_break_then_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 990, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 990, args,
                     "需要 [owner,target,fixed]");
    EFFECT_ARG_GUARD(g_core && g_core->break_round_effects && g_core->deal_pink_damage,
                     990, args, "需要内核原语 break_round_effects/deal_pink_damage");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int fixed = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && fixed > 0,
                     990, args, "需要双方侧位合法且 fixed>0");
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
    (void)g_core->deal_pink_damage(ctx, opp, fixed, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
int g1179_bucket_acting_side(const BattleContext* ctx) {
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

EffectResult effect_1179_grant_flush(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int arm_round = args.int_args[3];
    if (owner < 0 || owner > 1 || g1179_bucket_acting_side(ctx) != owner
        || arm_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
     
     
     
     
     
     
     
    ctx->grant_attack_boost(owner, 1179,  args.int_args[1] + 1,
                             args.int_args[2], BattleContext::BoostConsumption::OnDeclaration, BattleContext::BoostStage::Late);
    return EffectResult::kOk;
}

 
EffectResult effect_1179_break_then_counted_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1179, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1179, args,
                     "需要 [owner,target,times,pct]");
    EFFECT_ARG_GUARD(g_core && g_core->break_round_effects, 1179, args,
                     "需要内核原语 break_round_effects");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1
                         && times > 0 && pct > 0,
                     1179, args, "需要双方侧位合法且 times>0 && pct>0");
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
     
     
    const std::vector<int> payload{owner, times, pct, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1179, 0, owner, 1, EffectArgs(payload), &effect_1179_grant_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1179;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1083_later_break_round(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1083, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1083, args,
                     "需要 [owner,target]");
    EFFECT_ARG_GUARD(g_core && g_core->break_round_effects, 1083, args,
                     "需要内核原语 break_round_effects");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1,
                     1083, args, "需要双方侧位合法");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    (void)g_core->break_round_effects(ctx, opp);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(990, effect_990_break_then_fixed)
SKILL_EFFECT(1179, effect_1179_break_then_counted_amp)
SKILL_EFFECT(1083, effect_1083_later_break_round)
