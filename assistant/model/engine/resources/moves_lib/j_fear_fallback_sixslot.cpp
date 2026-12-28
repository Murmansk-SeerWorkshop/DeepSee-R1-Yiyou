 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k504LandedAuditBase = 996504100;    
 
constexpr int kSemanticToSlot[6] = {0, 2, 1, 3, 4, 5};


 
 
EffectResult effect_504_fear_or_six_slot_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 504, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 504, args,
                     "504 布局=[owner,target,概率,六槽增量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     504, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0, 504, args, "需要 概率 >= 0（在位即消费）");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }

     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, static_cast<int>(AbnormalStatusId::Fear), random_anomaly_duration(),
        owner, chance, ChanceSource::Skill);
    const bool landed = anomaly_triggered(r);
    ctx->plugin_storage[k504LandedAuditBase + owner] = landed ? 1 : 0;
    if (landed) {
        return EffectResult::kOk;
    }

     
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[3 + i];
        if (delta < 0) {
            if (g_core->stat_drop) {
                (void)g_core->stat_drop(ctx, target, kSemanticToSlot[i], -delta, owner);
            }
        } else if (delta > 0) {
            if (g_core->stat_change) {
                (void)g_core->stat_change(ctx, target, kSemanticToSlot[i], delta);
            }
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(504, effect_504_fear_or_six_slot_drop)
