 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

EffectResult effect_1923_seal_attack_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1923, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1923, args, "需要 [owner,target,rounds]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1, 1923, args,
                     "owner/target 越界");
    if (!g_core || !g_core->seal_skill || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->grant_skill_invalid(owner, target, ctx->on_stage[owner], 1923, SealKind::SEAL_ATTACK,
        0, rounds, false, EffectScope::ON_STAGE, ctx->is_second_mover(owner)
        ? EffectWindowKind::NextRounds : EffectWindowKind::InRounds);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1923, effect_1923_seal_attack_window);
