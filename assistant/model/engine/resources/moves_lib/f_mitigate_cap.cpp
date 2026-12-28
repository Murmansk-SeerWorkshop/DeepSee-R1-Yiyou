 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

 
EffectResult effect_766_break_then_cap(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int cap = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    const int r0 = ctx->roundCount;
     
     
    ctx->register_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [owner, opp, rounds, cap, r0](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
             
             
            if (d.attackerId != opp || !d.isRed || d.final <= 0) {
                return;
            }
            if (c->roundCount >= r0 + rounds) {
                return;    
            }
             
             
             
             
            if (c->ws.attack_credential[d.attackerId].ignore_damage_limit) {
                return;
            }
            if (d.final > cap) {
                d.final = cap;    
            }
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_811_next_hit_flat_reduce(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    auto acc = std::make_shared<int>(0);
    auto consumed = std::make_shared<bool>(false);
     
     
     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount,  1,
         false,
        [self, opp, acc](BattleContext*  , const BattleEvent& ev) {
            if (ev.actor != self || ev.target != opp || ev.amount <= 0) {
                return;
            }
            *acc += ev.amount;
        },
        WatcherScope::TEAM);
     
     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
        [self, acc, consumed](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self || *consumed) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;
            }
            *consumed = true;    
            if (*acc > 0) {
                d.final = std::max(0, d.final - *acc);
            }
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1034_break_then_immune_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
     
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
         rounds, ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds),  0,  false,
        EffectScope::ON_STAGE,  -1,  0,
         1034);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(766, effect_766_break_then_cap)
SKILL_EFFECT(811, effect_811_next_hit_flat_reduce)
SKILL_EFFECT(1034, effect_1034_break_then_immune_window)
