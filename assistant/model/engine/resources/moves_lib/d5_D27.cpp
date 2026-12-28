 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
std::vector<int> non_restriction_pool() {
    std::vector<int> pool = anomaly_pool_all();
    pool.erase(std::remove_if(pool.begin(), pool.end(),
                              [](int id) {
                                  return is_restriction_abnormal_status(
                                      static_cast<AbnormalStatusId>(id));
                              }),
               pool.end());
    return pool;
}

 
 
 
 
EffectResult effect_2175_random_anomalies_on_invalid(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core ||
        !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->attach_random_anomalies(ctx, target, non_restriction_pool(),
                                           2,  100, owner,
                                          ChanceSource::Skill);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2175, effect_2175_random_anomalies_on_invalid)
