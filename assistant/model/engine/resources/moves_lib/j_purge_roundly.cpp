 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
void j19_roundly_drop(BattleContext* ctx, int target, int slot_code, int magnitude,
                      int actor) {
    if (!ctx || !g_core || !g_core->stat_drop || magnitude <= 0) {
        return;
    }
    int slots[2] = {-1, -1};
    switch (slot_code) {
        case 1: slots[0] = 2; break;             
        case 2: slots[0] = 3; break;             
        case 3: slots[0] = 2; slots[1] = 3; break;    
        case 4: slots[0] = 4; break;             
        case 5: slots[0] = 5; break;             
        default: return;                          
    }
    for (const int slot : slots) {
        if (slot >= 0) {
            (void)g_core->stat_drop(ctx, target, slot, magnitude, actor);
        }
    }
}

 
EffectResult j19_759_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    j19_roundly_drop(ctx, args.int_args[1], args.int_args[2], args.int_args[3],
                     args.int_args[0]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_759_purge_then_roundly_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 759, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 759, args,
                     "759 布局=[owner,target,回合,槽位码,级数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int slot_code = args.int_args[3];
    const int magnitude = -args.int_args[4];    
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     759, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 759, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(magnitude > 0, 759, args, "需要 级数 ≠ 0（载体恒负）");
    if (!g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
     
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    if (start == ctx->roundCount) {
        j19_roundly_drop(ctx, target, slot_code, magnitude, owner);
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 759, rounds,
                          {owner, target, slot_code, magnitude}, &j19_759_round_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_978_drain_and_reverse(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 978, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 978, args,
                     "978 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     978, args, "需要 owner/target ∈ {0,1}");
    if (!g_core || !g_core->stat_boost_reversal) {
        return EffectResult::kOk;
    }
     
    int boosted[BattleContext::kAbilityLevelSlotCount]{};
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        boosted[i] = std::max(0, ctx->ability_levels[target][i]);
    }
    if (g_core->stat_boost_reversal(ctx, target) != StatReversalResult::REVERSED
        || !g_core->stat_change) {
        return EffectResult::kOk;    
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (boosted[i] > 0) {
            g_core->stat_change(ctx, owner, i, boosted[i]);
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(759, effect_759_purge_then_roundly_drop)
SKILL_EFFECT(978, effect_978_drain_and_reverse)
