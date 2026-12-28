 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAbilitySlots = 6;    
constexpr int kAbilityCap = 6;      

 
 
EffectResult effect_1177_double_boosts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1177, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1177, args,
                     "1177 布局=[owner,target]（0 参效果）");
    const int self = args.int_args[0];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1177, args, "owner 越界");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    bool any_positive = false;
    for (int slot = 0; slot < kAbilitySlots; ++slot) {
        if (ctx->ability_levels[self][slot] > 0) {
            any_positive = true;
            break;
        }
    }
    if (!any_positive) {
        return EffectResult::kOk;    
    }
     
     
     
    for (int slot = 0; slot < kAbilitySlots; ++slot) {
        const int level = ctx->ability_levels[self][slot];
        const int room = kAbilityCap - level;
        if (level > 0 && room > 0) {
            (void)g_core->stat_change(ctx, self, slot, std::min(level, room));
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1856_all_boost_mirror_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1856, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1856, args,
                     "1856 布局=[owner,target,增量]");
    const int self = args.int_args[0];
    const int delta = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 1856, args, "owner 越界");
    EFFECT_ARG_GUARD(delta > 0, 1856, args, "需要 增量 > 0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    int before[kAbilitySlots];
    bool any_negative = false;
    for (int slot = 0; slot < kAbilitySlots; ++slot) {
        before[slot] = ctx->ability_levels[self][slot];
        if (before[slot] < 0) {
            any_negative = true;
        }
    }
    for (int slot = 0; slot < kAbilitySlots; ++slot) {
        (void)g_core->stat_change(ctx, self, slot, delta);
    }
    if (any_negative) {
        for (int slot = 0; slot < kAbilitySlots; ++slot) {
            if (before[slot] < 0) {
                const int room = kAbilityCap - ctx->ability_levels[self][slot];
                const int extra = std::min(-before[slot], room);
                if (extra > 0) {
                    (void)g_core->stat_change(ctx, self, slot, extra);
                }
            }
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1177, effect_1177_double_boosts)
SKILL_EFFECT(1856, effect_1856_all_boost_mirror_drop)
