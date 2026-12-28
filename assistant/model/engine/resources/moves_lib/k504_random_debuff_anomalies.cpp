 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include <primitives/battle_primitives.h>

namespace {
EffectResult effect_2061_random_debuff_anomalies(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2061, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2061, args,
                     "2061布局=[owner,target,种数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 2061, args,
                     "需要对向双方");
    EFFECT_ARG_GUARD(count >= 0, 2061, args, "需要非负种数");
    if (count == 0 || !g_core || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    std::vector<int> pool;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (abnormal_status_kind(id) == AbnormalStatusKind::Debuff) {
            pool.push_back(id);
        }
    }
    (void)g_core->attach_random_anomalies(ctx, target, pool, count,  100,
                                          owner, ChanceSource::Skill);
    return EffectResult::kOk;
}
}   

SKILL_EFFECT(2061, effect_2061_random_debuff_anomalies)
