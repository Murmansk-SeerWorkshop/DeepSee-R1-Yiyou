 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int k1426GateBase = 991426100;    
constexpr int k1426ApplyBase = 991426200;   
constexpr int k554GateBase = 991554100;     
constexpr int k554HealedBase = 991554200;   

 
bool j308_has_any_drop(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] < 0) {
            return true;
        }
    }
    return false;
}

void j308_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

}   

 
 
EffectResult effect_1426_no_anomaly_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1426, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1426, args,
                     "1426 布局=[owner,target,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1426,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(chance > 0, 1426, args, "需要 概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1426, args,
                     "异常码越界（官方全集 ≤43）");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    if (ctx->has_any_active_abnormal_status(opp)) {
         
        j308_set_storage(ctx, k1426GateBase + owner * 2, 0);
        j308_set_storage(ctx, k1426ApplyBase + owner * 2, -1);
        return EffectResult::kOk;
    }
    j308_set_storage(ctx, k1426GateBase + owner * 2, 1);
    const ApplyAnomalyResult res = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    j308_set_storage(ctx, k1426ApplyBase + owner * 2, static_cast<int>(res));
    return EffectResult::kOk;
}

 
 
EffectResult effect_554_drop_state_full_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 554, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 554, args,
                     "554 布局=[owner,target]（args_num=0）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 554, args, "owner 越界");
    if (!j308_has_any_drop(ctx, owner)) {
        j308_set_storage(ctx, k554GateBase + owner * 2, 0);    
        j308_set_storage(ctx, k554HealedBase + owner * 2, 0);
        return EffectResult::kOk;
    }
    j308_set_storage(ctx, k554GateBase + owner * 2, 1);
    const int before = ctx->getPet(owner).hp;
    (void)heal_max_hp_fraction(ctx, owner, 1);    
    j308_set_storage(ctx, k554HealedBase + owner * 2, ctx->getPet(owner).hp - before);
    return EffectResult::kOk;
}

SKILL_EFFECT(1426, effect_1426_no_anomaly_chance_anomaly)
SKILL_EFFECT(554, effect_554_drop_state_full_heal)
