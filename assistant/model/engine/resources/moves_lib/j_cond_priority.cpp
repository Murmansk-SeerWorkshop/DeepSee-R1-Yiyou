 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_454_lowhp_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 454, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 454, args,
                     "布局=[owner,target,除数,先制量]");
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int bonus = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 454, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && bonus > 0, 454, args, "需要 除数/先制量 > 0");
     
    if (ctx->getPet(self).hp * denom >= max_hp_of(ctx, self)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[self] += bonus;
    return EffectResult::kOk;
}

 
EffectResult effect_1484_halfhp_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1484, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1484, args,
                     "布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1484, args, "需要 owner ∈ {0,1}");
    if (ctx->getPet(self).hp * 2 >= max_hp_of(ctx, self)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 1;
    return EffectResult::kOk;
}

 
EffectResult effect_1487_shield_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1487, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1487, args,
                     "布局=[owner,target]（on_selected 绑定）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1487, args, "需要 owner ∈ {0,1}");
    if (ctx->getPet(self).shield_bank_.total() <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += 1;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(454, effect_454_lowhp_priority)
SKILL_EFFECT(1484, effect_1484_halfhp_priority)
SKILL_EFFECT(1487, effect_1487_shield_priority)
