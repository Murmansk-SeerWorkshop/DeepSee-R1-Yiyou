 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "foe_bound.h"
#include "common.h"

#include <memory>
#include <vector>

namespace {

constexpr int kNzCount = 6;    

 
EffectResult effect_2500_optimal_element(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core
        || !g_core->restraint_multiplier) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = 1 - owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    static constexpr int kCandidates[5] = {20, 12, 9, 10, 223};    
    const int def_elem[2] = {ctx->ws.view_elementalAttributes[opp][0],
                             ctx->ws.view_elementalAttributes[opp][1]};
    double best = 0.0;
    bool any = false;
    for (const int e : kCandidates) {
        const int atk_elem[2] = {e, 0};    
        const double m = g_core->restraint_multiplier(atk_elem, def_elem);
        if (!any || m > best) {
            best = m;
            any = true;
        }
    }
    if (any) {
        ctx->ws.restraint_view[owner] = best;    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1922_break_rounds_hit_invalid(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp != 1 - owner || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
     
    const int start = ctx->round_effect_start_round(owner, rounds);
     
    ctx->rule_center_.grant_carrier(opp, 1922, rounds, start, EffectScope::ON_STAGE,
                                    ctx->round_effect_valid_id[opp]);
    foe_bound::seal(ctx, owner, 1922, SealKind::SEAL_ATTRIBUTE_HIT, rounds, true, start);
    return EffectResult::kOk;
}

 
EffectResult effect_1880_damage_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[1];
    if (owner < 0 || owner > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(pct);    
    return EffectResult::kOk;
}

EffectResult effect_1880_prio_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int prio = args.int_args[1];
    if (owner < 0 || owner > 1 || prio == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += prio;    
    return EffectResult::kOk;
}

EffectResult effect_1880_drain_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int dmg_rounds = args.int_args[2];    
    const int pct = args.int_args[3];           
    const int prio_rounds = args.int_args[4];   
    const int prio_bonus = args.int_args[5];    
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int moved = g_core->transfer_stat_boosts(ctx,  opp,  owner);
    if (moved > 0) {
         
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1880,
                                    dmg_rounds, {owner, pct},
                                    &effect_1880_damage_window_tick);
        return EffectResult::kOk;
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1880,
                                prio_rounds, {owner, prio_bonus},
                                &effect_1880_prio_window_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_2351_undeathed_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];        
    const int switch_rounds = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || amount <= 0 || switch_rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    int landed = 0;
    for (int i = 0; i < kNzCount; ++i) {
        const StatDropResult r = g_core->stat_drop(ctx, opp, i, amount,  self);
        if (r == StatDropResult::SUCCESS) {
            ++landed;    
        }
    }
    if (landed == 0) {
         
        ctx->rule_center_.grant_switch_lock(self, 2351, opp, switch_rounds,
                                            ctx->round_effect_start_round(self, switch_rounds));
    }
    return EffectResult::kOk;
}

EffectResult effect_2351_undeathed_drop_or_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2351, 0, self, 1, EffectArgs(std::vector<int>{self, opp,
                                                               args.int_args[2],
                                                               args.int_args[3]}),
                 &effect_2351_undeathed_bridge);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 2351;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2500, effect_2500_optimal_element);
SKILL_EFFECT(1922, effect_1922_break_rounds_hit_invalid);
SKILL_EFFECT(1880, effect_1880_drain_boosts);
SKILL_EFFECT(2351, effect_2351_undeathed_drop_or_lock);
 
