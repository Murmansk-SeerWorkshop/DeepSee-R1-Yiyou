 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1582Result1Base = 991582100;    
constexpr int k1582Result2Base = 991582101;    
constexpr int k1582ShieldBase = 991582200;     
constexpr int k1582FallbackBase = 991582300;   

void j296_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
bool j296_try_anomaly(BattleContext* ctx, int actor, int target, int pct, int anomaly,
                      int audit_key) {
    if (!g_core || !g_core->apply_anomaly_checked || pct <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        j296_set_storage(ctx, audit_key, -1);
        return false;    
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), actor, pct, ChanceSource::Skill);
    j296_set_storage(ctx, audit_key, static_cast<int>(r));
    return anomaly_triggered(r);
}

}   

 
 
EffectResult effect_1582_double_prob_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1582, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 7, 1582, args,
                     "1582 布局=[owner,target,pct1,码1,pct2,码2,盾]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct1 = args.int_args[2];
    const int anomaly1 = args.int_args[3];
    const int pct2 = args.int_args[4];
    const int anomaly2 = args.int_args[5];
    const int shield = args.int_args[6];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1582, args, "需要 owner/target ∈ {0,1}");
     
    EFFECT_ARG_GUARD(pct1 >= 0 && pct2 >= 0 && shield >= 0, 1582, args,
                     "需要 pct1/pct2/盾 ≥ 0");

    const bool fired1 = j296_try_anomaly(ctx, owner, opp, pct1, anomaly1,
                                         k1582Result1Base + owner);
    const bool fired2 = j296_try_anomaly(ctx, owner, owner, pct2, anomaly2,
                                         k1582Result2Base + owner);
    if (fired1 || fired2) {
        j296_set_storage(ctx, k1582FallbackBase + owner, 0);
        j296_set_storage(ctx, k1582ShieldBase + owner, 0);
        return EffectResult::kOk;    
    }
    j296_set_storage(ctx, k1582FallbackBase + owner, 1);
    j296_set_storage(ctx, k1582ShieldBase + owner, shield);
    if (shield > 0) {
        ctx->getPet(owner).shield_bank_.add( 0, shield,
                                             158200 + owner,  0);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1582, effect_1582_double_prob_shield)
