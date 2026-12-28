 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_571_detonate_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 571, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 571, args, "需要 [owner,target,amount,detonate_round]");
    EFFECT_ARG_GUARD(g_core && g_core->deal_pink_damage != nullptr, 571, args,
                     "需要 deal_pink_damage 原语");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    const int detonate_round = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 571, args,
                     "owner/target 越界");
    if (ctx->roundCount != detonate_round) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_571_delayed_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 571, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 571, args, "需要 [owner,target,延迟回合,固伤点数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 571, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 571, args, "需要 延迟回合>0 且 固伤点数>0");
     
     
     
    const int detonate_round = ctx->roundCount + rounds;
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, owner, 571,
                                rounds, {owner, target, amount, detonate_round},
                                &effect_571_detonate_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_611_arm_hit_watcher(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int armed_slot = args.int_args[3];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || armed_slot < 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->on_stage[self] != armed_slot) {
        return EffectResult::kOk;    
    }
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, self, ctx->roundCount,  1,  false,
        [self, amount](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != self) {
                return;    
            }
            if (!executed_skill_is_attack(c, self)) {
                return;    
            }
            if (!g_core || !g_core->deal_pink_damage) {
                return;
            }
            g_core->deal_pink_damage(c, 1 - self, amount, DamageKind::FIXED, self);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult effect_611_next_rounds_attack_bonus(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 611, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 611, args, "需要 [owner,target,回合数,附加点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 611,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 611, args, "需要 回合数>0 且 附加点数>0");
     
     
    const int armed_slot = ctx->on_stage[owner];
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 611, rounds,
                                {owner, opp, amount, armed_slot}, &effect_611_arm_hit_watcher);
    return EffectResult::kOk;
}

 
 
EffectResult effect_192_percent_current_hp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 192, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 192, args, "需要 [owner,target,百分比]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 192,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 192, args, "需要 pct > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    const int amount = ctx->getPet(owner).hp * pct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(571, effect_571_delayed_fixed)
SKILL_EFFECT(611, effect_611_next_rounds_attack_bonus)
SKILL_EFFECT(192, effect_192_percent_current_hp)
