 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "damage_conversion.h"
#include "limited_skill.h"

#include <memory>
#include <utility>

 
 
EffectResult effect_1314_taken_convert_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1314, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1314, args,
                     "1314 布局=[owner,target,counts]");
    const int self = args.int_args[0];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1314, args, "owner 越界");
    EFFECT_ARG_GUARD(counts > 0, 1314, args, "需要 counts>0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    damage_conversion::install(ctx, self, ctx->roundCount, 0, 990131400, counts,  true);
    return EffectResult::kOk;
}

 
 
EffectResult effect_138_first_parry_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 138, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 138, args,
                     "138 布局=[owner,target,rounds,denom]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 138, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 138, args, "需要 回合/分母 > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
     
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    if (self != first) {
        return EffectResult::kOk;
    }
     
    const int end_round_exclusive = ctx->roundCount + rounds;
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, denom, end_round_exclusive](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (c->roundCount >= end_round_exclusive) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            const int attacker = d.attackerId;
            const int immune_amount = d.final;    
            if (attacker < 0 || attacker > 1) {
                return;
            }
             
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
             
            const int reflect = immune_amount / denom;
            if (reflect > 0) {
                (void)g_core->deal_pink_damage(c, attacker, reflect, DamageKind::FIXED, self);
            }
        });
    return EffectResult::kOk;
}

SKILL_EFFECT(1314, effect_1314_taken_convert_heal)
SKILL_EFFECT(138, effect_138_first_parry_reflect)

STATE_DISPLAY(990131400, "受击转化剩余次数", "int")
