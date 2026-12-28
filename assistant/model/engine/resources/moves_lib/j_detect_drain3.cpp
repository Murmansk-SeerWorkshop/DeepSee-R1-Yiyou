 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
void j137_heal_by_final(BattleContext* c, int owner, int pct) {
    if (pct <= 0 || !g_core || !g_core->heal_amount) {
        return;
    }
    const DamageSnapshot& d = c->resolvedDamage;
    (void)g_core->heal_amount(c, owner, d.final * pct / 100);
}

 
 
EffectResult effect_1415_damage_heal_low_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1415, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1415, args,
                     "1415 布局=[owner,target,pct,pct_up]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    const int pct_up = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1415, args, "owner 越界");
    EFFECT_ARG_GUARD(pct > 0 && pct_up >= pct, 1415, args, "需要 pct>0 且 pct_up>=pct（提升至）");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, pct, pct_up](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId < 0 || d.defenderId > 1) {
                return;
            }
            if (!d.isRed || d.final <= 0) {
                return;    
            }
             
            const bool low = c->getPet(owner).hp < c->getPet(d.defenderId).hp;
            j137_heal_by_final(c, owner, low ? pct_up : pct);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_687_anomaly_gate_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 687, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 687, args,
                     "687 布局=[owner,target,异常码,pct]");
    const int owner = args.int_args[0];
    const int anomaly = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 687, args, "owner 越界");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 687, args, "异常码越界（≤43）");
    EFFECT_ARG_GUARD(pct > 0, 687, args, "需要 pct > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, anomaly, pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId < 0 || d.defenderId > 1) {
                return;
            }
            if (!d.isRed || d.final <= 0) {
                return;
            }
            if (!g_core->has_active_anomaly(c, d.defenderId, anomaly)) {
                return;    
            }
            j137_heal_by_final(c, owner, pct);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1415, effect_1415_damage_heal_low_up);
SKILL_EFFECT(687, effect_687_anomaly_gate_heal);
