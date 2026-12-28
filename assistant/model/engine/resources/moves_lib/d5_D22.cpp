 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../ade_7d8d2da6_totem.h"
#include <effects/future_link.h>

#include <memory>
#include <vector>

namespace {

void register_after_action_bridge(BattleContext* ctx, int owner, int effect_id,
                                  std::vector<int> ints, EffectFn fn) {
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(effect_id, 0, owner, 1, EffectArgs(ints), fn);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner, 1, ctx->roundCount);
        ce->source_id_ = effect_id;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
}

 
EffectResult effect_2110_future_link_restraint(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core
        || !g_core->restraint_multiplier) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int foe_elem[2] = {ctx->ws.view_elementalAttributes[opp][0],
                             ctx->ws.view_elementalAttributes[opp][1]};
    double bonus = 0.0;
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[self]) {
            continue;    
        }
        const int lv = future_link_level(ctx, self, slot);
        if (lv <= 0) {
            continue;
        }
        const int pet_elem[2] = {ctx->seerRobot[self].elfPets[slot].elementalAttributes[0],
                                 ctx->seerRobot[self].elfPets[slot].elementalAttributes[1]};
        bool match = false;
        for (int a = 0; a < 2 && !match; ++a) {
            const int pa = pet_elem[a];
            if (pa == 0) {
                continue;
            }
            for (int b = 0; b < 2; ++b) {
                if (foe_elem[b] != 0 && pa == foe_elem[b]) {
                    match = true;
                    break;
                }
            }
        }
        if (match) {
            bonus += 0.5 * lv;
        }
    }
    if (bonus <= 0.0) {
        return EffectResult::kOk;    
    }
    const double natural = g_core->restraint_multiplier(ctx->ws.skill_element_view[self],
                                                        foe_elem);
     
    double factor = natural + bonus;
    const auto it = ctx->plugin_storage.find(4288000 + opp);
    if (it != ctx->plugin_storage.end()) {
        const auto* v = std::any_cast<ade_7d8d2da6::Totem>(&it->second);
        if (v && v->active)
            factor = std::min(factor, 2.0);
    }
    ctx->ws.restraint_view[self] = factor;
    return EffectResult::kOk;
}

 
EffectResult effect_1740_pp_fixed_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->deal_pink_damage || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int per = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || per <= 0) {
        return EffectResult::kOk;
    }
     
    int not_full = 0;
    for (int i = 0; i < 4; ++i) {
        const Skills& s = ctx->seerRobot[self].elfPets[ctx->on_stage[self]].skills[i];
        if (s.pp != -1 && s.pp < s.maxPP) {
            ++not_full;
        }
    }
    if (not_full <= 0) {
        return EffectResult::kOk;
    }
     
    const bool immune = ctx->is_immune(opp, ImmunityType::PINK_DAMAGE, ctx->currentState)
        && !ctx->rule_center_.has_attach_pierce(ctx, self, kPiercePink, ctx->roundCount);
    (void)g_core->deal_pink_damage(ctx, opp, per * not_full, DamageKind::FIXED, self);
    if (immune) {
         
        (void)g_core->deal_true_damage(ctx, opp, 200, self);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1821_restore_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->pp_restore(ctx, self, amount,  false);
    return EffectResult::kOk;
}

EffectResult effect_1821_restore_pp_on_undeath(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    register_after_action_bridge(ctx, self, 1821, {self, opp, amount},
                                 &effect_1821_restore_bridge);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2110, effect_2110_future_link_restraint);
SKILL_EFFECT(1740, effect_1740_pp_fixed_damage);
SKILL_EFFECT(1821, effect_1821_restore_pp_on_undeath);
