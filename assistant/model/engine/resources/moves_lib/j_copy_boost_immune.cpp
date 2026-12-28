 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kCopiedAuditBase = 991949100;     
constexpr int kImmuneAuditBase = 991949200;     

void j304_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

}   

 
 
EffectResult effect_1949_copy_boost_then_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1949, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1949, args,
                     "1949 布局=[owner,target,次数]（args_num=1）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1949,
                     args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
     
    int copied = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[opp][i];
        if (lv <= 0) {
            continue;
        }
        ++copied;
        (void)g_core->stat_change(ctx, owner, i, lv);    
    }
    j304_set_storage(ctx, kCopiedAuditBase + owner, copied);
    if (copied == 0) {
        j304_set_storage(ctx, kImmuneAuditBase + owner, 0);
        return EffectResult::kOk;    
    }
     
    if (counts > 0) {
        (void)ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                   0,  0,
                                   0,  false,
                                  EffectScope::ON_STAGE,  counts,
                                   1949);
        j304_set_storage(ctx, kImmuneAuditBase + owner, counts);
    } else {
        j304_set_storage(ctx, kImmuneAuditBase + owner, 0);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1949, effect_1949_copy_boost_then_immune)
