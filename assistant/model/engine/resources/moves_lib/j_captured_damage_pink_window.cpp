 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

#include <memory>

namespace {

constexpr int k829AuditBase = 990829100;    

 
EffectResult effect_829_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || ctx->roundCount < args.int_args[3]) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || amount <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_829_captured_damage_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 829, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 829, args,
                     "829 布局=[owner,target,回合,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     829, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 829, args, "需要 回合/分母 > 0");
    auto armed = std::make_shared<bool>(true);
    auto registered_round = std::make_shared<int>(ctx->roundCount);
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, opp, rounds, denom, armed, registered_round](BattleContext* c,
                                                            int bucket_owner) {
            if (!c || bucket_owner != self || !*armed) {
                return;
            }
            if (c->roundCount != *registered_round) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != self || d.defenderId != opp || !d.isRed) {
                return;
            }
            *armed = false;
            const int amount = d.final / denom;
            if (amount <= 0) {
                return;
            }
            c->plugin_storage[k829AuditBase + self] = amount;
             
            const int start = c->round_effect_start_round(
                self, rounds, EffectWindowKind::NextRounds);
            Effect e(829, 0, self, rounds, EffectArgs(std::vector<int>{self, opp, amount, start}),
                     &effect_829_tick);
            auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_END, self,
                                                         rounds, start);
            ce->source_id_ = 0;    
            c->register_skill_effect(State::BATTLE_ROUND_END, self, std::move(ce));
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(829, effect_829_captured_damage_pink_window)
