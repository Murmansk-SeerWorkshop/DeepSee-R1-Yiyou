 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "feedback_reset.h"

namespace {

constexpr int kLandedAuditBase = 991289100;    
constexpr int kSealAuditBase = 991289200;      

void j298_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

}   

 
 
EffectResult effect_1289_reflect_double_then_seal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1289, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1289, args,
                     "1289 布局=[owner,target,次数]（args_num=1）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int seal_count = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1289,
                     args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    int landed = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int depth = ctx->ability_levels[owner][i];
        if (depth >= 0) {
            continue;
        }
        if (g_core->stat_drop(ctx, opp, i, -2 * depth, owner) == StatDropResult::SUCCESS) {
            ++landed;
        }
    }
    j298_set_storage(ctx, kLandedAuditBase + owner, landed);
    if (landed == 0) {
        j298_set_storage(ctx, kSealAuditBase + owner, 0);
        return EffectResult::kOk;    
    }
    finish_drop_feedback(ctx, owner, true);
     
    if (seal_count > 0 && g_core->seal_skill) {
        (void)g_core->seal_skill(ctx,  owner,  opp,  1289,
                                  true,  true,  seal_count,
                                  0,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
        j298_set_storage(ctx, kSealAuditBase + owner, seal_count);
    } else {
        j298_set_storage(ctx, kSealAuditBase + owner, 0);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1289, effect_1289_reflect_double_then_seal)
