 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k2104AuditBase = 1021040000;   
constexpr int k2200AuditBase = 1022000000;   

inline void set_audit(BattleContext* ctx, int base, int owner, int slot, int value) {
    ctx->plugin_storage[base + owner * 16 + slot] = value;
}

 
 
 
 
EffectResult effect_2104_unboosted_reflect_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2104, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2104, args,
                     "2104 布局=[owner,opp,回合]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp == 1 - owner,
                     2104, args, "需要 owner/opp 为对向双方");
    EFFECT_ARG_GUARD(rounds > 0, 2104, args, "需要 回合 > 0（在位即消费，禁缺省改默认）");

     
    if (ctx->getPet(opp).hp <= 0) {
        set_audit(ctx, k2104AuditBase, owner, 0, 2);
        return EffectResult::kOk;
    }
     
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        if (ctx->ability_levels[opp][slot] > 0) {
            set_audit(ctx, k2104AuditBase, owner, 0, 0);
            return EffectResult::kOk;
        }
    }
     
     
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         rounds,  0,
                         false, EffectScope::ON_STAGE,
                         0,  2104,
                         ImmunityTier::Modern);
    ctx->rule_center_.grant_reflect(owner,  -1,  2104,
                                     owner, rounds, EffectScope::ON_STAGE, 0,
                                    ctx->round_effect_start_round(owner, rounds));
    set_audit(ctx, k2104AuditBase, owner, 0, 1);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2200_dual_apply_then_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2200, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2200, args,
                     "2200 布局=[owner,opp,异常码0,异常码1]（int_count>=4）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code0 = args.int_args[2];
    const int code1 = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp == 1 - owner,
                     2200, args, "需要 owner/opp 为对向双方");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(code0) && is_valid_abnormal_status_id(code1),
                     2200, args, "异常码非法");

    set_audit(ctx, k2200AuditBase, owner, 3, code0);
    set_audit(ctx, k2200AuditBase, owner, 4, code1);
    set_audit(ctx, k2200AuditBase, owner, 5, 0);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_audit(ctx, k2200AuditBase, owner, 0, -1);
        set_audit(ctx, k2200AuditBase, owner, 1, -1);
        set_audit(ctx, k2200AuditBase, owner, 2, -1);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }

     
     
    const int duration = random_anomaly_duration();
    const ApplyAnomalyResult r_self = g_core->apply_anomaly_checked(
        ctx, owner, code0, duration,  owner,  100, ChanceSource::Skill);
    const ApplyAnomalyResult r_opp = g_core->apply_anomaly_checked(
        ctx, opp, code0, duration,  owner,  100, ChanceSource::Skill);
    const bool self_landed = anomaly_triggered(r_self);
    const bool opp_landed = anomaly_triggered(r_opp);
    set_audit(ctx, k2200AuditBase, owner, 0, self_landed ? 1 : 0);
    set_audit(ctx, k2200AuditBase, owner, 1, opp_landed ? 1 : 0);

     
    const bool fallback = !self_landed || !opp_landed;
    set_audit(ctx, k2200AuditBase, owner, 2, fallback ? 1 : 0);
    if (fallback) {
        (void)g_core->apply_anomaly_checked(ctx, opp, code1, random_anomaly_duration(),
                                             owner,  100,
                                            ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2104, effect_2104_unboosted_reflect_window)
SKILL_EFFECT(2200, effect_2200_dual_apply_then_fallback)
