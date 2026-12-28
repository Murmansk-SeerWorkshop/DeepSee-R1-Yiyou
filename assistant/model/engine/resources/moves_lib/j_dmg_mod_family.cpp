 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

 
EffectResult effect_1265_counted_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1265, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1265, args,
                     "布局=[owner,target,times,pct]");
    const int self = args.int_args[0];
    const int times = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && times > 0 && pct > 0, 1265, args,
                     "需要 times>0 && pct>0");
    auto counts = std::make_shared<int>(times);
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
        [self, pct, counts](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self || *counts <= 0) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
             
            if (d.defenderId != self || !d.isRed || d.isDirect || d.final <= 0) {
                return;
            }
            --*counts;
            d.reduce_general(pct);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_566_ignore_def(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 566, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 566, args,
                     "布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 566, args, "owner 越界");
    EFFECT_ARG_GUARD(pct > 0, 566, args, "需要 pct>0");
     
    ctx->ws.defense_ignore_pct[1 - self] += pct;
    return EffectResult::kOk;
}

 
EffectResult effect_567_predator_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 567, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 567, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 567, args, "owner 越界");
    const auto& elements = ctx->ws.view_elementalAttributes;
    if (!g_core || !g_core->restraint_multiplier ||
        g_core->restraint_multiplier(elements[1-self], elements[self]) <= 1.0) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, self, 100);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1265, effect_1265_counted_reduce)
SKILL_EFFECT(566, effect_566_ignore_def)
SKILL_EFFECT(567, effect_567_predator_double)
