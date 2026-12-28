 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult effect_863_second_mover_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];    
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0
        || acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    const int start = ctx->roundCount + 1;
    ctx->rule_center_.grant_seal(
        owner,  -1,  863, target, SealKind::SEAL_ATTACK,
         0,  rounds + 1,  false, EffectScope::ON_STAGE,
        [start](BattleContext* c, int, int, bool) {
            return c && c->roundCount >= start;
        },
        ctx->round_effect_valid_id[owner]);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(863, effect_863_second_mover_seal_attack);
