 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kImmuneBase = 991511000;    
constexpr int kReflectBase = 991511100;   

 
 
EffectResult effect_1511_first_immune_predator_reflect(BattleContext* ctx,
                                                       const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1511, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1511, args,
                     "1511 布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1511, args, "owner 越界");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 1511, args, "反弹率须在 [0,100]");
    if (ctx->is_second_mover(self)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[kImmuneBase + self] = 0;
    ctx->plugin_storage[kReflectBase + self] = 0;
    const int arm_round = ctx->roundCount;
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, pct, arm_round](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self || !g_core || c->roundCount != arm_round) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            const int attacker = d.attackerId;
            if (attacker < 0 || attacker > 1 || attacker == self) {
                return;
            }
            const int immune_amount = d.final;    
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
            c->plugin_storage[kImmuneBase + self] = immune_amount;
            if (pct <= 0 || !is_predator(c, self)) {
                return;    
            }
            const int reflect = immune_amount * pct / 100;
            c->plugin_storage[kReflectBase + self] = reflect;
            if (reflect > 0 && g_core->deal_pink_damage) {
                (void)g_core->deal_pink_damage(c, attacker, reflect,
                                               DamageKind::PERCENT_VALUE, self);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1511, effect_1511_first_immune_predator_reflect)
