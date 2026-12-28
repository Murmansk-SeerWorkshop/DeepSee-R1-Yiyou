 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k95AuditBase = 990095000;   

 
 
EffectResult effect_95_sleep_crit_gate(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 95, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 95, args,
                     "95 布局=[owner,target,sixteenths]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int sixteenths = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 95, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(sixteenths > 0, 95, args, "需要 sixteenths>0");

    const bool sleeping = g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, opp, static_cast<int>(AbnormalStatusId::Sleep));

     
    ctx->plugin_storage[k95AuditBase + owner] = sleeping ? (625 * sixteenths) : 0;

    if (sleeping) {
         
        ctx->ws.crit_rate_add[owner] += 6.25f * static_cast<float>(sixteenths);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(95, effect_95_sleep_crit_gate)
