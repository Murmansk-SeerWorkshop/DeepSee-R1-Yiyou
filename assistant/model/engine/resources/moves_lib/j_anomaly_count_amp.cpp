 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 991207300;    

 
 
EffectResult effect_2073_anomaly_count_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2073, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2073, args,
                     "2073 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2073, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 2073, args, "需要 pct > 0");

    int kinds = 0;
    if (g_core && g_core->has_active_anomaly) {
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (g_core->has_active_anomaly(ctx, target, id)) {
                ++kinds;
            }
        }
    }
    const int bonus = kinds * pct;
    ctx->plugin_storage[kAuditBase + owner] = bonus;
    if (bonus != 0) {
        EffectArgs amp_args(std::vector<int>{owner, target, bonus});
        (void)effect_set_damage_amp_extra(ctx, amp_args);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2073, effect_2073_anomaly_count_amp)
