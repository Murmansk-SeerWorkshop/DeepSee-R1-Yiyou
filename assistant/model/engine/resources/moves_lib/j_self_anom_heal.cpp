 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_2196_self_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2196, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2196, args,
                     "2196 布局=[owner,target,概率,异常码]");
    const int self = args.int_args[0];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     2196, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0, 2196, args, "需要 概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2196, args,
                     "需要 异常码 ∈ [0,43]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, self, anomaly, random_anomaly_duration(),
                                        self, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_770_foe_anomaly_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 770, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 770, args,
                     "770 布局=[owner,target]（零参 bind_participants）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     770, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->has_active_anomaly || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    for (int id = 0; id <= 43; ++id) {
        if (g_core->has_active_anomaly(ctx, opp, id)) {
            (void)heal_max_hp_fraction(ctx, owner, 1);    
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;    
}

}   

SKILL_EFFECT(2196, effect_2196_self_anomaly)
SKILL_EFFECT(770, effect_770_foe_anomaly_heal)
