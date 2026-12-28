 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k150ApplyAuditBase = 991500000;   
constexpr int k150DeltaAuditBase = 991500100;   
constexpr int k588FirstAuditBase = 995880000;   
constexpr int k588RollAuditBase = 995880100;    

 
inline void apply_def_spdef(BattleContext* ctx, int owner, int target, int delta) {
    if (!ctx || owner < 0 || owner > 1 || target < 0 || target > 1 || delta == 0 || !g_core) {
        return;
    }
    for (const int stat : { 2,  3}) {
        if (delta < 0) {
            if (g_core->stat_drop) {
                (void)g_core->stat_drop(ctx, target, stat, -delta, owner);
            }
        } else if (g_core->stat_change) {
            (void)g_core->stat_change(ctx, target, stat, delta);
        }
    }
}

 
EffectResult j292_150_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int delta = args.int_args[2];
    const int r0 = args.int_args[3];
    const int rounds = args.int_args[4];
    if (ctx->roundCount <= r0 || ctx->roundCount > r0 + rounds - 1) {
        return EffectResult::kOk;    
    }
    apply_def_spdef(ctx, owner, target, delta);
    const auto it = ctx->plugin_storage.find(k150ApplyAuditBase + owner);
    ctx->plugin_storage[k150ApplyAuditBase + owner] =
        (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0)) + 1;
    return EffectResult::kOk;
}

 
 
EffectResult effect_150_def_spdef_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 150, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 150, args,
                     "150 布局=[owner,target,回合,幅度]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int delta = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     150, args, "需要 owner/target ∈ {0,1}");
     
    ctx->plugin_storage[k150ApplyAuditBase + owner] = 0;
    ctx->plugin_storage[k150DeltaAuditBase + owner] = delta;
    if (rounds <= 0 || delta == 0) {
        return EffectResult::kOk;
    }
     
     
    apply_def_spdef(ctx, owner, target, delta);
    ctx->plugin_storage[k150ApplyAuditBase + owner] = 1;
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_END, owner, 150, rounds - 1,
                                    {owner, target, delta, ctx->roundCount, rounds},
                                    &j292_150_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_588_first_move_self_stat(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 588, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 588, args,
                     "588 布局=[owner,target,概率,能力槽,幅度]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int stat = args.int_args[3];
    const int delta = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     588, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(stat >= 0 && stat < BattleContext::kAbilityLevelSlotCount, 588, args,
                     "能力槽越界（0..5）");
    const bool first = acting_side_is_first(ctx);
    ctx->plugin_storage[k588FirstAuditBase + owner] = first ? 1 : 0;
    ctx->plugin_storage[k588RollAuditBase + owner] = 0;
     
    if (!first || delta == 0 || !roll_skill_percent(*ctx, 588, 0, owner, owner, pct)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k588RollAuditBase + owner] = 1;
    if (g_core && g_core->stat_change) {
        (void)g_core->stat_change(ctx, owner, stat, delta);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(150, effect_150_def_spdef_window)
SKILL_EFFECT(588, effect_588_first_move_self_stat)
