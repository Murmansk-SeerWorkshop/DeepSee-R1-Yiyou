 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kSemanticToSlot[6] = {0, 2, 1, 3, 4, 5};

constexpr int k590ScaleAuditBase = 995902100;    
constexpr int k625ScaleAuditBase = 995902200;    

 
inline void apply_six_slot_weaken(BattleContext* ctx, int owner, int target,
                                  const int* deltas, int scale) {
    if (!g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = deltas[i];
        if (delta < 0) {
            (void)g_core->stat_drop(ctx, target, kSemanticToSlot[i], -delta * scale, owner);
        }
    }
}

 
inline bool target_is_weakened(const BattleContext* ctx, int target) {
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[target][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_590_weaken_chance_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 590, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 590, args,
                     "590 布局=[owner,target,六槽增量,概率]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     590, args, "需要 owner/target ∈ {0,1}");
    const int chance = args.int_args[8];
    EFFECT_ARG_GUARD(chance >= 0, 590, args, "需要 概率 >= 0（在位即消费，0=永不翻倍）");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    const int scale = roll_skill_percent(*ctx, 590, 0, owner, target, chance) ? 2 : 1;
    ctx->plugin_storage[k590ScaleAuditBase + owner] = scale;
    apply_six_slot_weaken(ctx, owner, target, args.int_args + 2, scale);
    return EffectResult::kOk;
}

 
 
EffectResult effect_625_weaken_cond_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 625, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 625, args,
                     "625 布局=[owner,target,六槽增量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     625, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    const int scale = target_is_weakened(ctx, target) ? 2 : 1;
    ctx->plugin_storage[k625ScaleAuditBase + owner] = scale;
    apply_six_slot_weaken(ctx, owner, target, args.int_args + 2, scale);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(590, effect_590_weaken_chance_double)
SKILL_EFFECT(625, effect_625_weaken_cond_double)
