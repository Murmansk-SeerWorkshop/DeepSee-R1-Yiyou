 
 
 
#include "common.h"
#include "use_window.h"
#include "../ade_afa3e96e_rules.h"

namespace {

 

 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
EffectResult effect_1737_pp_fixed_with_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int coef = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || coef <= 0) {
        return EffectResult::kOk;
    }
     
    const ElfPet& self = ctx->getPet(owner);
    int lost_pp = 0;
    for (const Skills& sk : self.skills) {
        if (sk.pp < 0 || sk.maxPP < 0) {
            continue;    
        }
        lost_pp += std::max(0, sk.maxPP - sk.pp);
    }
    if (lost_pp <= 0) {
        return EffectResult::kOk;    
    }
    const int amount = lost_pp * coef;
    if (g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
     
    const PinkDamageResolved& r = ctx->resolvedPink;
    if (r.target == target && r.final <= 0 && r.absorbed == 0
        && g_core && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, target, r.raw, owner);    
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
constexpr int kShenshenFixedTicks = 1531;

EffectResult effect_1531_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
     
    if (args.int_count>=4 && args.int_args[3]==1) {
        g_core->deal_true_damage(ctx,target,max_hp_of(ctx,owner)*amount/100,owner);
        return EffectResult::kOk;
    }
    if (g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    const PinkDamageResolved& r = ctx->resolvedPink;
     
    if (args.int_count < 5 || !args.int_args[4]) return EffectResult::kOk;
    if (r.target == target && r.final <= 0 && r.absorbed == 0
        && g_core && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, target, r.raw, owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_1531_round_fixed_with_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    const int pos = ctx->executing_skill_slot(owner);
     
    const bool punish = pos >= 0 && pos < 5 && ctx->getPet(owner).skills[pos].id == 27020;
     
    register_round_effect(ctx, State::BATTLE_FIRST_SKILL_EFFECT, owner, kShenshenFixedTicks,
                          rounds, {owner, target, amount, args.int_args[4], int(punish)}, &effect_1531_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_SKILL_EFFECT, owner, kShenshenFixedTicks,
                          rounds, {owner, target, amount, args.int_args[4], int(punish)}, &effect_1531_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
constexpr int kShenmingDrainTicks = 2077;
constexpr int kShenmingLowThreshold = 180;    

EffectResult effect_2077_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    int drain = args.int_args[2];
    const int denom = args.int_args[3];
    const int true_amount = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || drain <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
    if (denom > 0 && max_hp > 0 && self.hp * denom < max_hp) {
        drain *= 2;    
    }
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    if (ade_afa3e96e::absorb(ctx, owner, drain) < kShenmingLowThreshold) {
        g_core->deal_true_damage(ctx, target, true_amount, owner);
        ade_afa3e96e::layer(ctx, owner, ade_afa3e96e::value(ctx, owner, ade_afa3e96e::form));
    }
    return EffectResult::kOk;
}

EffectResult effect_2077_round_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int drain = args.int_args[3];
    const int denom = args.int_args[4];
    const int true_amount = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0 || drain <= 0) {
        return EffectResult::kOk;
    }
    const std::vector<int> tick_args{owner, target, drain, denom, true_amount};
     
    for (State state : {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT})
        register_cast_window<effect_2077_drain>(ctx, state, owner, kShenmingDrainTicks, rounds, tick_args);
    return EffectResult::kOk;
}


 
     
     
    SKILL_EFFECT(1737, effect_1737_pp_fixed_with_true);    
    SKILL_EFFECT(1531, effect_1531_round_fixed_with_true);  
    SKILL_EFFECT(2077, effect_2077_round_drain);            

}   
