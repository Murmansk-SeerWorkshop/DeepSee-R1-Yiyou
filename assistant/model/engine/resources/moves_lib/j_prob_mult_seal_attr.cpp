 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include "../damage_amp.h"

namespace {

constexpr int k921AuditBase = 990921100;    

 
 
EffectResult effect_921_prob_mult_or_seal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 921, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 921, args,
                     "921 布局=[owner,target,概率,倍数,回合]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int mult = args.int_args[3];
    const int rounds = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     921, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 921, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(mult >= 1, 921, args, "需要 倍数 ≥ 1");
    EFFECT_ARG_GUARD(rounds >= 0, 921, args, "需要 回合 ≥ 0");

    const bool rolled = roll_skill_percent(*ctx, 921, 0, owner, target, pct);
    ctx->plugin_storage[k921AuditBase + owner] = rolled ? 1 : 0;
    if (!rolled) {
         
        if (rounds > 0 && g_core && g_core->seal_skill) {
            (void)g_core->seal_skill(ctx, owner, target,  921,
                                      true,  false,
                                      0,  rounds,
                                      true,  -1,
                                     EffectScope::ON_STAGE,  false,
                                      100,
                                      false);
        }
        return EffectResult::kOk;
    }
    if (mult <= 1) {
        return EffectResult::kOk;    
    }
    amp_extra(ctx, owner, (mult - 1) * 100);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(921, effect_921_prob_mult_or_seal)
