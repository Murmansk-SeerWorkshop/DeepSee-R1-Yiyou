 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_513_anom_power_purge(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 513, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 513, args,
                     "513 布局=[owner,target]（零参 bind_participants）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     513, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int fire = static_cast<int>(AbnormalStatusId::Burn);
    const int poison = static_cast<int>(AbnormalStatusId::Poison);
    const int frostbite = static_cast<int>(AbnormalStatusId::Frostbite);
    const bool boosted = g_core->has_active_anomaly(ctx, self, fire)
                      || g_core->has_active_anomaly(ctx, self, poison)
                      || g_core->has_active_anomaly(ctx, self, frostbite);
    if (boosted) {
        const int view = ctx->ws.skill_power_view[self];
        if (view > 0) {
            ctx->ws.skill_power_view[self] = view * 2;    
        }
        const int cleared[] = {fire, poison, frostbite};
        g_core->cure_anomalies(ctx, self, cleared, 3);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(513, effect_513_anom_power_purge)
