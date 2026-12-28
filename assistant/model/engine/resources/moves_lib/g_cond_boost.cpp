 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../damage_amp.h"

namespace {

 
 
int count_boost_kinds_g3(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
 
 
 
EffectResult effect_999_per_boost_kind_damage_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 999, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 999, args,
                     "需要 [owner,target,每档种数,提升百分点]");
    const int owner = args.int_args[0];
    const int per_kinds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 999, args, "owner 越界");
    EFFECT_ARG_GUARD(per_kinds > 0 && pct > 0, 999, args, "需要 每档种数>0 且 百分点>0");
    const int kinds = count_boost_kinds_g3(ctx, owner);
    if (kinds <= 0) {
        return EffectResult::kOk;    
    }
    const int bonus = kinds / per_kinds * pct;
    if (bonus <= 0) {
        return EffectResult::kOk;    
    }
    int(&slots)[4] = ctx->ws.damage_add_extra_mul[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = bonus;
            break;
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1360_higher_hp_damage_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1360, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1360, args,
                     "需要 [owner,target,提升百分点]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     1360, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0, 1360, args, "需要 百分点 > 0");
    if (ctx->getPet(owner).hp <= ctx->getPet(opp).hp) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_609_foe_status_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 609, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 609, args,
                     "需要 [owner,target,官方异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int status_id = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     609, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(status_id >= 0 && status_id <= kOfficialAbnormalStatusMaxId, 609, args,
                     "官方异常码越界（0..43）");
    if (!g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    if (!g_core->has_active_anomaly(ctx, opp, status_id)) {
        return EffectResult::kOk;    
    }
    amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(999, effect_999_per_boost_kind_damage_up);
SKILL_EFFECT(1360, effect_1360_higher_hp_damage_up);
SKILL_EFFECT(609, effect_609_foe_status_power_double);
