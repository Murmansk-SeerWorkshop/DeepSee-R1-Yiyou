 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
 
 
 
EffectResult effect_2592_no_damage_stat_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2592, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2592, args,
                     "2592 布局=[owner,target,归属,属性码]（args_num=2）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int whose = args.int_args[2];
    const int stat_code = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2592, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(whose == 0 || whose == 1, 2592, args, "需要 归属 ∈ {0=自身,1=对手}");
    EFFECT_ARG_GUARD(stat_code >= 0 && stat_code <= 4, 2592, args,
                     "需要 属性码 ∈ [0,4]（官方序 0攻/1防/2特攻/3特防/4速）");

     
     
    if (ctx->ws.round_taken_attack_damage[target] > 0 ||
        ctx->ws.shield_damage_absorbed[target][ctx->on_stage[target]] > 0) {
        return EffectResult::kOk;
    }

     
    int slot = -1;
    switch (stat_code) {
        case 0: slot = static_cast<int>(NumericalPropertyIndex::PHYSICAL_ATTACK); break;
        case 1: slot = static_cast<int>(NumericalPropertyIndex::DEFENSE); break;
        case 2: slot = static_cast<int>(NumericalPropertyIndex::SPECIAL_ATTACK); break;
        case 3: slot = static_cast<int>(NumericalPropertyIndex::SPECIAL_DEFENSE); break;
        case 4: slot = static_cast<int>(NumericalPropertyIndex::SPEED); break;
        default: return EffectResult::kOk;
    }
    const int stat_owner = (whose == 0) ? owner : target;
    const int value = ctx->ws.getTempAbilityValue(stat_owner,
                                                  static_cast<NumericalPropertyIndex>(slot));
    if (value <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    (void)g_core->deal_pink_damage(ctx, target, value, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2593_invalid_break_petrify(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2593, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2593, args,
                     "2593 布局=[owner,target]（args_num=0 仍带双参）");
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int target = 1 - owner;
     
     
     
     
     
     
     
     
    if (g_core && g_core->break_round_effects) {
        (void)g_core->break_round_effects(ctx, target);
    }
     
     
     
    if (g_core && g_core->apply_anomaly) {
        (void)g_core->apply_anomaly(ctx, target,
                                    static_cast<int>(AbnormalStatusId::Petrify),
                                     -1, owner);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2592, effect_2592_no_damage_stat_fixed)
SKILL_EFFECT(2593, effect_2593_invalid_break_petrify)
