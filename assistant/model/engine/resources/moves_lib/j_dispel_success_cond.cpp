 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
constexpr int kSemanticToEngineSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
 
 
EffectResult effect_655_dispel_success_cond(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 655, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 10, 655, args,
                     "655 布局=[owner,target,消除对象,后缀目标,六槽×6]（int_count>=10）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int dispel_sel = args.int_args[2];
    const int suffix_target_sel = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 655,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(dispel_sel == 0 || dispel_sel == 1, 655, args, "需要 消除对象 ∈ {0,1}");
    EFFECT_ARG_GUARD(suffix_target_sel == 0 || suffix_target_sel == 1, 655, args,
                     "需要 后缀目标 ∈ {0,1}");
    if (!g_core || !g_core->stat_drop || !g_core->stat_change) {
        return EffectResult::kOk;
    }

     
    int cleared = 0;
    if (dispel_sel == 0) {
        if (!g_core->clear_stat_boosts) {
            return EffectResult::kOk;
        }
        cleared = g_core->clear_stat_boosts(ctx, opp);    
    } else {
        if (!g_core->clear_stat_drops) {
            return EffectResult::kOk;
        }
        cleared = g_core->clear_stat_drops(ctx, owner);   
    }
    if (cleared <= 0) {
        return EffectResult::kOk;    
    }

    const int target = (suffix_target_sel == 1) ? owner : opp;
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[4 + i];
        if (delta == 0) {
            continue;
        }
         
         
        if (delta < 0) {
            (void)g_core->stat_drop(ctx, target, kSemanticToEngineSlot[i], -delta, owner);
        } else {
            (void)g_core->stat_change(ctx, target, kSemanticToEngineSlot[i], delta);
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(655, effect_655_dispel_success_cond);
