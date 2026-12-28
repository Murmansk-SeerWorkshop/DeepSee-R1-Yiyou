 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include "../wuji_shengwu_runtime.h"

namespace {

 
EffectResult effect_1395_first_mover_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    ctx->crit_happened[owner] = true;           
    return EffectResult::kOk;
}

 
EffectResult effect_2343_weiqie_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int opp_slot = ctx->on_stage[target];
    auto& opp_storage = ctx->seerRobot[target].elfPets[opp_slot].on_stage_storage;
    if (!wuji_mark_active(opp_storage, kWujiWeiqieKey, ctx->roundCount)) {
        return EffectResult::kOk;    
    }
    const int end = any_int_or(opp_storage[kWujiWeiqieKey]);
    const int rounds = end - ctx->roundCount;
    if (rounds <= 0) {
        return EffectResult::kOk;
    }
     
    g_core->seal_skill(ctx,  owner,  target,  2343,
                        true,  true,  0,
                        rounds,  false,  
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
EffectResult effect_2252_immune_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp > 0) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY,  ~0ULL,
                         0,  0,
                         2252,  false,
                        EffectScope::ON_STAGE,  counts,
                         2252);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1395, effect_1395_first_mover_crit);
SKILL_EFFECT(2343, effect_2343_weiqie_seal);
SKILL_EFFECT(2252, effect_2252_immune_tick);
