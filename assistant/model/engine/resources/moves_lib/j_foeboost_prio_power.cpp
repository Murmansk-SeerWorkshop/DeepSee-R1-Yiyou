 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
bool j103_foe_has_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
EffectResult j103_power_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
     
    auto& view = c->ws.skill_power_view[self];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_539_foeboost_prio_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 539, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 539, args,
                     "539 布局=[owner,target]（零参补位）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 539, args, "owner 越界");
    if (!j103_foe_has_boost(ctx, 1 - owner)) {
        return EffectResult::kOk;    
    }
     
    ctx->ws.preemptive_level[owner] += 1;
     
    const std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    for (const State st :
         {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT}) {
        register_round_effect(ctx, st, owner, 539,  1, payload,
                              &j103_power_tick);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(539, effect_539_foeboost_prio_power)
