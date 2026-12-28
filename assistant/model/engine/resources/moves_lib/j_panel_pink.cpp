 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "ramp_uses.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
void j106_on_skill_used(BattleContext* c, const BattleEvent& ev, int owner, int pct,
                        int start, int expire) {
    if (!c || c->roundCount < start || c->roundCount >= expire) {
        return;    
    }
    if (ev.actor != owner || ev.used_attribute || ev.target < 0 || ev.target > 1) {
        return;    
    }
    if (!g_core || !g_core->deal_pink_damage) {
        return;
    }
     
    const int def_sum = c->ws.getTempAbilityValue(owner, NumericalPropertyIndex::DEFENSE)
        + c->ws.getTempAbilityValue(owner, NumericalPropertyIndex::SPECIAL_DEFENSE);
    const int pink = def_sum * pct / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(c, ev.target, pink, DamageKind::PERCENT_VALUE, owner);
    }
}

}   

 
 
EffectResult effect_1186_def_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1186, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1186, args,
                     "1186 布局=[owner,target,回合,pct]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1186, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 1186, args, "需要 回合/pct > 0");
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds);
    const int expire = start + rounds;
     
    const int duration = (start - ctx->roundCount) + rounds;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, duration,  false,
        [owner, pct, start, expire](BattleContext* c, const BattleEvent& ev) {
            j106_on_skill_used(c, ev, owner, pct, start, expire);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1163_panel_pink_growing(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1163, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1163, args,
                     "1163 布局=[owner,target,base,inc,cap]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int inc = args.int_args[3];
    const int cap = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1 && self != target,
                     1163, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(base > 0 && inc > 0 && cap > 0, 1163, args, "需要 base/inc/cap > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int uses = any_int_or(ctx->getPet(self).on_stage_storage[1163]);
    const int pct = std::min(cap, base + std::max(0, uses - 1) * inc);
    const auto& panel = ctx->getPet(self).numericalBase;
    const int sum = panel[NumericalPropertyIndex::SPECIAL_ATTACK] + panel[NumericalPropertyIndex::SPEED];
    const int pink = sum * pct / 100;
    if (pink > 0) {
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(1186, effect_1186_def_pink_window)
CARRY_EFFECT(1163, watch_ramp_uses)
SKILL_EFFECT(1163, effect_1163_panel_pink_growing)
