 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

 
EffectResult j48_732_crit_gate_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->crit_happened[owner]) {
        return EffectResult::kOk;    
    }
    if (!g_core) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta == 0) {
            continue;
        }
        const int slot = kStatMap[i];
        if (delta < 0) {
            if (g_core->stat_drop) {
                (void)g_core->stat_drop(ctx, target, slot, -delta, owner);    
            }
        } else if (g_core->stat_change) {
            (void)g_core->stat_change(ctx, owner, slot, delta);               
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_732_no_crit_sixslot(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 732, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 732, args,
                     "732 布局=[owner,target,六槽×6]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     732, args, "需要 owner/target ∈ {0,1}");
    const std::vector<int> payload(args.int_args, args.int_args + args.int_count);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 732,  1, payload,
                              &j48_732_crit_gate_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(732, effect_732_no_crit_sixslot)
