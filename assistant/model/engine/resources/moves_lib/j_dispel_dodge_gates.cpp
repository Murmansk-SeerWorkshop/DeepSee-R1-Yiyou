 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

 
EffectResult j28_568_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = 1.0f;    
    return EffectResult::kOk;
}

 
 
EffectResult effect_568_dispel_dodge_all(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 568, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 568, args,
                     "568 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     568, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 568, args, "需要 回合 > 0");
    if (!g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
     
    if (g_core->clear_stat_drops(ctx, self) <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->ws.dodge_rate[self] = 1.0f;
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 568, rounds, {self},
                          &j28_568_dodge_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_664_first_attack_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 664, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 664, args,
                     "664 布局=[owner,target]（0 参效果）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     664, args, "需要 owner/target ∈ {0,1}");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    if (ctx) {
        ctx->rule_center_.grant_immune(
            self, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
             1, ctx->roundCount,  0,  false,
            EffectScope::ON_STAGE,  -1,  0,
             664);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1018_low_hit_immune_reflect(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1018, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1018, args,
                     "1018 布局=[owner,target,回合,阈值]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1018, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 1018, args, "需要 回合/阈值 > 0");
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, threshold, start, expire](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            const int attacker = d.attackerId;
            if (attacker < 0 || attacker > 1 || d.final >= threshold) {
                return;    
            }
            const int immune_amount = d.final;    
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
            if (g_core && g_core->deal_pink_damage) {
                (void)g_core->deal_pink_damage(c, attacker, immune_amount, DamageKind::FIXED,
                                               self);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(568, effect_568_dispel_dodge_all)
SKILL_EFFECT(664, effect_664_first_attack_immune)
SKILL_EFFECT(1018, effect_1018_low_hit_immune_reflect)
