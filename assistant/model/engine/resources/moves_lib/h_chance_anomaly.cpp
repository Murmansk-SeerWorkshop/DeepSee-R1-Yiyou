#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <set>
#include <vector>

#include <abnormal-system/abnormal-types.h>

namespace {

 
 
EffectResult effect_99_chance_confusion(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 99, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 99, args,
                     "99 布局=[owner,target,概率]（int_count>=3）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     99, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 99, args, "需要 0 ≤ 概率 ≤ 100");
    if (!g_core || !g_core->apply_anomaly_checked || chance <= 0) {
        return EffectResult::kOk;    
    }
    g_core->apply_anomaly_checked(ctx, target, static_cast<int>(AbnormalStatusId::Confusion),
                                  random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_451_random_triple_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 451, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 451, args,
                     "451 布局=[owner,target,概率,种数]（int_count>=4）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int kinds = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     451, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance >= 0 && chance <= 100, 451, args, "需要 0 ≤ 概率 ≤ 100");
    EFFECT_ARG_GUARD(kinds >= 1 && kinds <= 3, 451, args, "需要 1 ≤ 种数 ≤ 3");
    if (!g_core || !g_core->apply_anomaly_checked || chance <= 0) {
        return EffectResult::kOk;
    }
     
    ChanceOption pool[] = {{static_cast<int>(AbnormalStatusId::Burn), 1},
                           {static_cast<int>(AbnormalStatusId::Frostbite), 1},
                           {static_cast<int>(AbnormalStatusId::Poison), 1}};
    std::set<int> picked;
    while (static_cast<int>(picked.size()) < kinds) {
         
        const int anomaly = choose_skill_rejection_slot(*ctx, 451, 0, owner, target, pool);
        picked.insert(anomaly);
        for (auto& option : pool) {
            if (option.id == anomaly) option.weight = 0;
        }
    }
    for (const int anomaly : picked) {
         
        g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(), owner,
                                      chance, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(99, effect_99_chance_confusion);
SKILL_EFFECT(451, effect_451_random_triple_anomaly);
