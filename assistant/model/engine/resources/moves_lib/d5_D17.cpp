 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {


bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED;
}

 
int defeated_foe_slot(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return -1;
    }
    const int foe = 1 - owner;
    const int foe_slot = ctx->on_stage[foe];
    if (ctx->seerRobot[foe].elfPets[foe_slot].hp > 0) {
        return -1;
    }
    if (ctx->last_damage_actor[foe][foe_slot] != owner) {
        return -1;
    }
    return foe_slot;
}

 
EffectResult effect_1734_break_fear_amp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int amp = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const bool had_round = ctx->has_round_effects(target) || ctx->rule_center_.has_round_type(target);
    if (!had_round) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);    
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS)
        return EffectResult::kOk;
    if (roll_skill_percent(*ctx, 1734, 0, owner, target, chance) && g_core->apply_anomaly) {
        (void)anomaly_landed(g_core->apply_anomaly(ctx, target, status,
                                                   random_anomaly_duration(), owner));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1734, effect_1734_break_fear_amp);
