#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
constexpr int kLonghunWiredFlag = 38090001;

 
int bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
 
void ensure_longhun_wiring(BattleContext* ctx) {
    if (!ctx || ctx->plugin_storage.count(kLonghunWiredFlag)) {
        return;
    }
    ctx->plugin_storage[kLonghunWiredFlag] = true;
    for (int owner = 0; owner < 2; ++owner) {
         
         
        ctx->register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || d.final <= 0) {
                    return;
                }
                if (!c->rule_center_.has_carrier(bucket_owner, 1452, c->roundCount)) {
                    return;
                }
                const int pct = choose_skill_range(*c, 1452, 0, owner, d.defenderId, 50, 100);    
                d.addPct += pct;
                d.final += d.final * pct / 100;
            });
         
         
        ctx->register_default_pink_effect(
            PinkDamagePhase::REDUCE_EXTRA, owner,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                PinkDamageResolved& p = c->resolvedPink;
                if (p.target != bucket_owner || p.final <= 0) {
                    return;
                }
                if (!c->rule_center_.has_carrier(bucket_owner, 1453, c->roundCount)) {
                    return;
                }
                p.final = p.final * 75 / 100;
            });
    }
}

 
 
 

 
 
EffectResult effect_1452_preempt_musthit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[self] += 3;    
    ctx->ws.must_hit_grant[self] = true;    
    return EffectResult::kOk;
}

EffectResult effect_skill_1452(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    ensure_longhun_wiring(ctx);
     
    ctx->rule_center_.grant_carrier(
        owner,  1452, rounds,
        ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds),
        EffectScope::ON_STAGE,  ctx->round_effect_valid_id[owner]);
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1452, rounds,
                                {owner, 1 - owner}, &effect_1452_preempt_musthit_tick);
    return EffectResult::kOk;
}

 
 
 

 
 
EffectResult effect_1453_pp_zero_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (bucket_acting_side(ctx) != self || !used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    if (!ctx->rule_center_.has_carrier(self, 1453, ctx->roundCount)) {
        return EffectResult::kOk;
    }
    ElfPet& opp = ctx->getPet(target);
    std::vector<int> candidates;
    for (std::size_t i = 0; i < opp.skills.size(); ++i) {
        if (opp.skills[i].pp > 0) {
            candidates.push_back(static_cast<int>(i));
        }
    }
    if (candidates.empty()) {
        return EffectResult::kOk;
    }
    const int pick = candidates[choose_skill_range(*ctx, 1453, 0, self, target, 0,
                                                   static_cast<int>(candidates.size()) - 1)];
    (void)g_core->pp_zero_slot(ctx, target, pick,  self);
    return EffectResult::kOk;
}

EffectResult effect_skill_1453(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    ensure_longhun_wiring(ctx);
    ctx->rule_center_.grant_carrier(
        owner,  1453, rounds,
        ctx->round_effect_start_round(owner, rounds, EffectWindowKind::NextRounds),
        EffectScope::ON_STAGE,  ctx->round_effect_valid_id[owner]);
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_next_rounds_effect(ctx, st, owner, 1453, rounds, {owner, 1 - owner},
                                    &effect_1453_pp_zero_tick);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1452, effect_skill_1452)
SKILL_EFFECT(1453, effect_skill_1453)
