 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
int count_boost_kinds_f5(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
 
EffectResult effect_186_second_mover_stat_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 186, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 5, 186, args, "需要 [owner,target,slot,percent,levels]");
    EFFECT_ARG_GUARD(g_core && g_core->stat_change != nullptr, 186, args,
                     "需要 stat_change 原语");
    const int owner = args.int_args[0];
    const int slot = args.int_args[2];
    const int percent = args.int_args[3];
    const int levels = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 186, args, "owner 越界");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 186, args,
                     "等级槽越界（0攻 1特攻 2防 3特防 4速 5命中）");
    if (acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*ctx, 186, 0, owner, owner, percent)) {
        return EffectResult::kOk;    
    }
    (void)g_core->stat_change(ctx, owner, slot, levels);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1344_all_stats_up_second_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1344, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1344, args, "需要 [owner,target,up]");
    const int owner = args.int_args[0];
    const int up = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1344, args, "owner 越界");
    if (up <= 0) {
        return EffectResult::kOk;
    }
    all_stats_up(ctx, owner, up);
    if (!acting_side_is_first(ctx)) {
        all_stats_up(ctx, owner, up);    
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1472_boost_cond_damage_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1472, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_count >= 3, 1472, args, "需要 [owner,target,pct]");
    const int owner = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1472, args, "owner 越界");
    if (pct <= 0 || count_boost_kinds_f5(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);
    if (acting_side_is_first(ctx)) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(186, effect_186_second_mover_stat_up);
SKILL_EFFECT(1344, effect_1344_all_stats_up_second_double);
SKILL_EFFECT(1472, effect_1472_boost_cond_damage_up);
