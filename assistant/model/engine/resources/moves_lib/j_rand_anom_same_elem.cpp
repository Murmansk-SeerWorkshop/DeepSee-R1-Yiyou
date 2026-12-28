 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_1291_threshold_rand_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1291, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1291, args,
                     "1291 布局=[owner,target,阈值,概率,种数]");
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int chance = args.int_args[3];
    const int count = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1291, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && chance > 0 && count > 0, 1291, args,
                     "需要 阈值/概率/种数 > 0");
    if (!g_core || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, opp, threshold, chance, count, round = ctx->roundCount](BattleContext* c, int bucket_owner) {
            if (!c || c->roundCount != round || bucket_owner != owner || !g_core
                || !g_core->attach_random_anomalies) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != opp) {
                return;
            }
            if (!d.isRed || d.final <= threshold) {
                return;    
            }
            (void)g_core->attach_random_anomalies(c, opp, anomaly_pool_all(), count,
                                                  chance, owner, ChanceSource::Skill);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1291, effect_1291_threshold_rand_anomaly)
