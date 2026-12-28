 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <numerical-calculation/calculation.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int k876PinkAuditBase = 998760000;    
constexpr int k876SumAuditBase = 998760100;     
constexpr int k812StageAuditBase = 998120000;   
constexpr int k812PctAuditBase = 998120100;     
constexpr int k812TickAuditBase = 998120200;    
constexpr int k812RawStageBase = 998120300;     
constexpr int kAbilitySlotSpeed = 4;            

 
 
EffectResult effect_876_stat_sum_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 876, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 876, args,
                     "876 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     876, args, "需要 owner/target ∈ {0,1}");
     
    ctx->plugin_storage[k876PinkAuditBase + owner] = 0;
    if (pct <= 0 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
     
    const int sum = ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::DEFENSE)
        + ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPECIAL_DEFENSE)
        + ctx->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPEED);
    ctx->plugin_storage[k876SumAuditBase + owner] = sum;
    const int pink = checked_pct_mul(sum, pct - 100, "effect_876");
    ctx->plugin_storage[k876PinkAuditBase + owner] = pink;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult j293_812_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->reduce_max_hp_pct) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target || denom <= 0) {
        return EffectResult::kOk;
    }
     
    const int raw_stage = ctx->ability_levels[owner][kAbilitySlotSpeed];
    ctx->plugin_storage[k812RawStageBase + owner] = raw_stage;
    const int stage = raw_stage > 0 ? raw_stage : 0;
    ctx->plugin_storage[k812StageAuditBase + owner] = stage;
    ctx->plugin_storage[k812PctAuditBase + owner] = 0;
    const auto it = ctx->plugin_storage.find(k812TickAuditBase + owner);
    ctx->plugin_storage[k812TickAuditBase + owner] =
        (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    if (stage <= 0) {
        return EffectResult::kOk;    
    }
    const int pct = stage * 100 / denom;
    ctx->plugin_storage[k812PctAuditBase + owner] = pct;
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->reduce_max_hp_pct(ctx, target, ctx->on_stage[target], pct,  1);
    return EffectResult::kOk;
}

 
 
EffectResult effect_812_speed_stage_maxhp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 812, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 812, args,
                     "812 布局=[owner,target,denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     812, args, "需要 owner/target ∈ {0,1}");
    if (denom <= 0) {
        return EffectResult::kOk;    
    }
     
    const int slot = ctx->executing_skill_slot(owner);
    if (slot >= 0 && slot < 5 && ctx->getPet(owner).skills[slot].id == 28702) {
        const int levels = ctx->ability_level(owner, kAbilitySlotSpeed);
        if (levels <= 0) return EffectResult::kOk;
        const auto phase = State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END;
        Effect e(812, 0, owner, 1, EffectArgs(std::vector<int>{owner, target, denom, levels}),
            [](BattleContext* c, const EffectArgs& x) {
                const auto* p = x.int_args;
                const int amount = max_hp_of(c, p[1]) * p[3] / p[2];
                g_core->deal_pink_damage(c, p[1], amount, DamageKind::PERCENT_VALUE, p[0]);
                return EffectResult::kOk;
            });
        ctx->register_skill_effect(phase, owner, std::make_unique<ContinuousEffect>(e, phase, owner, 1, ctx->roundCount));
        return EffectResult::kOk;
    }
     
     
    Effect e(812, 0, owner,  -1,
             EffectArgs(std::vector<int>{owner, target, denom}), &j293_812_round_end_tick);
    const auto phase = State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END;
    auto ce = std::make_unique<ContinuousEffect>(e, phase, owner, -1, ctx->roundCount);
    ce->source_id_ = 812;
    ctx->register_skill_effect(phase, owner, std::move(ce));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(876, effect_876_stat_sum_pink)
SKILL_EFFECT(812, effect_812_speed_stage_maxhp)
