 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_496_crit_full_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 496, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 2, 496, args, "需要 [owner,占位]");
    EFFECT_ARG_GUARD(g_core && g_core->heal_amount != nullptr, 496, args,
                     "需要 heal_amount 原语");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 496, args, "owner 越界");
    if (!ctx->crit_happened[owner]) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));
    return EffectResult::kOk;
}

 
EffectResult effect_553_crit_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 553, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 4, 553, args, "需要 [owner,占位,prob,anomaly]");
    EFFECT_ARG_GUARD(g_core && g_core->apply_anomaly_checked != nullptr, 553, args,
                     "需要 apply_anomaly_checked 原语");
    const int owner = args.int_args[0];
    const int prob = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 553, args, "owner 越界");
    if (!ctx->crit_happened[owner]) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, 1 - owner, anomaly, random_anomaly_duration(),
                                        owner, prob, ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(496, effect_496_crit_full_heal);
SKILL_EFFECT(553, effect_553_crit_anomaly);
