 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

constexpr int k439AuditBase = 990439100;    

 
bool j313_self_in_condition(const BattleContext* ctx, int self) {
    if (ctx->has_any_active_abnormal_status(self)) {
        return true;    
    }
    for (int slot = 0; slot < BattleContext::kAbilityLevelSlotCount; ++slot) {
        if (ctx->ability_levels[self][slot] < 0) {
            return true;    
        }
    }
    return false;
}

 
 
EffectResult j313_439_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || amount <= 0) {
        return EffectResult::kOk;
    }
    if (!j313_self_in_condition(ctx, self)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->fixed_damage) {
        (void)g_core->fixed_damage(ctx, opp, amount);
    }
    const auto it = ctx->plugin_storage.find(k439AuditBase + self);
    const int ticks = (it == ctx->plugin_storage.end()) ? 0 : any_int_or(it->second);
    ctx->plugin_storage[k439AuditBase + self] = ticks + 1;
    return EffectResult::kOk;
}

 
 
EffectResult effect_439_self_degraded_round_end_fixed(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 439, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 439, args,
                     "439 布局=[owner,target,回合,固伤]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 439, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 439, args, "需要 回合/固伤 > 0");
    register_round_effect(ctx, State::BATTLE_ROUND_END, self, 439, rounds,
                          {self, opp, amount}, &j313_439_round_end_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_189_onhit_attacker_stat_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 189, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 189, args,
                     "189 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     189, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 189, args, "需要 回合 > 0");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, self, 189, limited_skill::kAttackedEvents, rounds,
        [self](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 189)) {
                return;
            }
             
            (void)g_core->stat_drop(c, ev.actor, 0, 1, self);
            (void)g_core->stat_drop(c, ev.actor, 1, 1, self);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(439, effect_439_self_degraded_round_end_fixed)
SKILL_EFFECT(189, effect_189_onhit_attacker_stat_drop)
