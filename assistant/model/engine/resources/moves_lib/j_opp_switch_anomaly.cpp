 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

namespace {

 
 
EffectResult effect_2040_opp_switch_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2040, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2040, args,
                     "2040 布局=[owner,target,回合,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2040, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 2040, args, "需要 回合 > 0");
     
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 2040, args, "需要 概率 ∈ [0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 2040, args, "需要 异常码 ∈ [0,43]");
     
    limited_skill::during(ctx, owner, 2040, EventType::EVENT_SWAP, rounds,
        [owner, target, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != target || !g_core || !g_core->apply_anomaly_checked) return;
             
            if (c->getPet(target).hp <= 0) {
                return;
            }
            (void)g_core->apply_anomaly_checked(c, target, anomaly, random_anomaly_duration(),
                                                owner, chance, ChanceSource::Skill);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2040, effect_2040_opp_switch_anomaly)
