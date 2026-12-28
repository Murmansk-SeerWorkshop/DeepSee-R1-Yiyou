 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j136_second_mover_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 
EffectResult j136_chance_crit_or_drop(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int drop = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp || drop <= 0) {
        return EffectResult::kOk;
    }
     
     
    if (!acting_side_is_first(ctx) &&
        (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT ||
         ctx->ws.hit_invalid_detected[owner] || ctx->ws.skill_effect_source[owner].active)) {
        return EffectResult::kOk;
    }
    if (acting_side_is_first(ctx) && roll_skill_percent(*ctx, 1465, 0, owner, opp, 50)) {
        ctx->ws.must_crit[owner] = true;
        return EffectResult::kOk;
    }
    if (g_core && g_core->stat_drop) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            (void)g_core->stat_drop(ctx, opp, i, drop, owner);
        }
    }
    return EffectResult::kOk;
}

 
void j136_register_action_start_tick(BattleContext* ctx, int owner, int effect_id,
                                     State trigger, EffectFn tick,
                                     std::vector<int> payload) {
    (void)register_round_effect(ctx, trigger, owner, effect_id,  1,
                                std::move(payload), tick);
}

 
EffectResult effect_1527_second_mover_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1527, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1527, args,
                     "1527 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1527, args, "需要 owner ∈ {0,1}");
    j136_register_action_start_tick(ctx, owner, 1527, State::BATTLE_SECOND_ACTION_START,
                                    &j136_second_mover_must_crit, {owner});
    return EffectResult::kOk;
}

 
EffectResult effect_1465_first_chance_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1465, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1465, args,
                     "1465 布局=[owner,target,降幅]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int drop = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1465, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(drop > 0, 1465, args, "需要 降幅 > 0");
    j136_register_action_start_tick(ctx, owner, 1465, State::BATTLE_FIRST_ACTION_START,
                                    &j136_chance_crit_or_drop, {owner, opp, drop});
    register_round_effect(ctx, State::BATTLE_SECOND_SKILL_EFFECT, owner, 1465, 1,
                          {owner, opp, drop}, &j136_chance_crit_or_drop);
    return EffectResult::kOk;
}

 
EffectResult j136_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 
EffectResult effect_461_lowhp_persistent_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 461, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 461, args,
                     "461 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && denom > 0, 461, args,
                     "需要 owner∈{0,1} 分母>0");
    const int hp = ctx->getPet(owner).hp;
    const int max_hp = max_hp_of(ctx, owner);
    if (hp * denom >= max_hp) {
        return EffectResult::kOk;    
    }
    (void)register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 461,
                                       99, std::vector<int>{owner},
                                      &j136_must_crit_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1527, effect_1527_second_mover_crit)
SKILL_EFFECT(1465, effect_1465_first_chance_crit)
SKILL_EFFECT(461, effect_461_lowhp_persistent_crit)
