 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
EffectResult j31_934_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int side = args.int_args[0];
    const int amount = args.int_args[1];
    if (side < 0 || side > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[side] += amount;    
    return EffectResult::kOk;
}

 
 
EffectResult effect_1878_break_fail_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1878, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1878, args,
                     "1878 布局=[owner,target,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1878, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1878, args, "需要 分母 > 0");
    if (!g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
     
    if (g_core->break_round_effects(ctx, target) != BreakResult::NO_EFFECTS) {
        return EffectResult::kOk;
    }
    if (g_core->drain_hp) {
        (void)g_core->drain_hp(ctx,  owner,  target, denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1460_stat_value_percent_hit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1460, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1460, args,
                     "1460 布局=[owner,target,归属,属性码,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int whose = args.int_args[2];
    const int stat_code = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1460, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(whose == 0 || whose == 1, 1460, args, "需要 归属 ∈ {0=自身,1=对手}");
    EFFECT_ARG_GUARD(stat_code >= 0 && stat_code <= 4, 1460, args, "需要 属性码 ∈ [0,4]");
    EFFECT_ARG_GUARD(pct > 0, 1460, args, "需要 pct > 0");
     
    int slot = -1;
    switch (stat_code) {
        case 0: slot = static_cast<int>(NumericalPropertyIndex::PHYSICAL_ATTACK); break;
        case 1: slot = static_cast<int>(NumericalPropertyIndex::DEFENSE); break;
        case 2: slot = static_cast<int>(NumericalPropertyIndex::SPECIAL_ATTACK); break;
        case 3: slot = static_cast<int>(NumericalPropertyIndex::SPECIAL_DEFENSE); break;
        case 4: slot = static_cast<int>(NumericalPropertyIndex::SPEED); break;
        default: return EffectResult::kOk;
    }
     
     
     
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int stat_owner = (whose == 0) ? owner : target;
    const int value = ctx->ws.getTempAbilityValue(stat_owner,
                                                  static_cast<NumericalPropertyIndex>(slot));
    const bool first = acting_side_is_first(ctx);
    const int amount = value * pct / 100 * (first ? 2 : 1);
    if (amount > 0) {
        (void)g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
EffectResult effect_934_defeat_next_priority_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 934, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 934, args,
                     "934 布局=[owner,target,回合,先制降幅]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = -args.int_args[3];    
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     934, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && amount < 0, 934, args, "需要 回合>0 且 降幅>0");
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
         false,
        [owner, opp, rounds, amount](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != opp) {
                return;
            }
             
             
             
            register_next_rounds_effect(c, State::BATTLE_FIRST_MOVE_RIGHT, owner, 934, rounds,
                                        {opp, amount}, &j31_934_priority_tick);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1878, effect_1878_break_fail_drain)
SKILL_EFFECT(1460, effect_1460_stat_value_percent_hit)
SKILL_EFFECT(934, effect_934_defeat_next_priority_down)
