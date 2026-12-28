 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j243_965_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int levels = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp || levels <= 0) {
        return EffectResult::kOk;
    }
     
     
    if (!executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, opp, i, levels, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_965_hit_all_down_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 965, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 965, args,
                     "965 布局=[owner,target,rounds,levels]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int levels = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 965,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (rounds <= 0 || levels <= 0) {
        return EffectResult::kOk;
    }
     
    j243_965_tick(ctx, EffectArgs(std::vector<int>{owner, opp, levels}));
     
    for (const State st :
         {State::BATTLE_FIRST_ON_SKILL_HIT, State::BATTLE_SECOND_ON_SKILL_HIT}) {
        register_round_effect(ctx, st, owner,  965, rounds,
                              {owner, opp, levels}, &j243_965_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(965, effect_965_hit_all_down_window)
