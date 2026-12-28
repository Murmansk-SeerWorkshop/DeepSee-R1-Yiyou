 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
int j27_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult effect_845_high_hp_power_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 845, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 845, args,
                     "布局=[owner,target,denom,pct]");
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 845, args, "owner 越界");
    EFFECT_ARG_GUARD(denom > 0 && pct > 0, 845, args, "需要 denom>0 && pct>0");
    const int hp = ctx->getPet(self).hp;
    if (hp <= max_hp_of(ctx, self) / denom) {
        return EffectResult::kOk;    
    }
    const int view = ctx->ws.skill_power_view[self];
    if (view > 0) {
        ctx->ws.skill_power_view[self] = view + view * pct / 100;    
    }
    return EffectResult::kOk;
}

 
EffectResult j27_709_kill_double_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->stat_change || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1 || j27_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
    if (c->getPet(1 - self).hp > 0) {
        return EffectResult::kOk;    
    }
    bool any_boost = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (c->ability_levels[self][i] > 0) {
            any_boost = true;
        }
    }
    if (!any_boost) {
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

 
EffectResult effect_709_kill_double_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 709, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 709, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 709, args, "owner 越界");
    const std::vector<int> payload{self, 1 - self};
     
    for (const State st :
         {State::BATTLE_FIRST_ACTION_END, State::BATTLE_SECOND_ACTION_END}) {
        Effect probe(709, 0, self, -1, EffectArgs(payload), &j27_709_kill_double_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 709;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult effect_808_per_boost_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 808, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 808, args,
                     "布局=[owner,target,amount]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 808, args,
                     "owner/target 越界");
    EFFECT_ARG_GUARD(amount > 0, 808, args, "需要 amount>0");
    if (!g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    int kinds = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[self][i] > 0) {
            ++kinds;    
        }
    }
    if (kinds <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->fixed_damage(ctx, opp, kinds * amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(845, effect_845_high_hp_power_up)
SKILL_EFFECT(709, effect_709_kill_double_boosts)
SKILL_EFFECT(808, effect_808_per_boost_fixed)
