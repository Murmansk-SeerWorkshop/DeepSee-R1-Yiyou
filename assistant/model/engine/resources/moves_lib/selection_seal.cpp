#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
#include "ade_fa7053b3_common.h"
 
 
 
 
#include "common.h"
#include "ade_fa7053b3_heal.h"

constexpr int kActionSelectSkill = 1;   

namespace {

EffectResult effect_skill_2006(BattleContext* context, const EffectArgs& args) {
    if (!context || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }

    const int self = args.int_args[0];
     
     
    const int opp = (self == 0) ? 1 : 0;
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }

     
     
    const int grant_id = g_core->seal_skill(
        context,  self,  opp,  2006,
         false,  true,  1,
         0,  true,
         -1, EffectScope::ON_STAGE,  false,
         100,  false);
    if (grant_id <= 0) {
        return EffectResult::kOk;
    }

     
    auto watcher_id = std::make_shared<int>(-1);
    *watcher_id = context->event_center_.register_watcher(
        EventType::EVENT_SKILL_ARMOR_RESOLVED,
        self,
        context->roundCount,
        0,       
        false,   
        [self, grant_id, watcher_id](BattleContext* ctx, const BattleEvent& ev) {
            if (!ctx || ev.grant_id != grant_id || !ev.blocked) return;
            ctx->event_center_.remove_watcher(*watcher_id);
             
            all_stats_up(ctx, self == 0 ? 1 : 0, +1);    
        },
        WatcherScope::ON_STAGE, context->watcher_valid_id[self]    
    );

    return EffectResult::kOk;
}

 









 
 
 
 
EffectResult effect_2000_conditional_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    bool opponent_boosted = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[target][i] > 0) {
            opponent_boosted = true;
            break;
        }
    }
    if (!opponent_boosted) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += 1;   
     
     
     
     
     
    ctx->ws.must_hit_grant[owner] = true;
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_2126_skill_invalid_compensation(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int target = 1 - owner;
     
    if (g_core && g_core->break_round_effects) g_core->break_round_effects(ctx, target);
     
     
    if (g_core && g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, target);
    }
     
    if (g_core && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, target,
                              static_cast<int>(AbnormalStatusId::Incinerate),
                               -1, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_781_zhixu_zhizhu(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];   
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->break_round_effects || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) == BreakResult::SUCCESS) {
         
        g_core->seal_skill(ctx, owner, opp,  781,  true,  false,
                            1,  rounds,  true,
                            -1, EffectScope::ON_STAGE,  false,
                            100,  false);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_xiaoqiang_bixian(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int opp = owner == 0 ? 1 : 0;
    if (g_core && g_core->clear_stat_boosts(ctx, opp) > 0) {   
        g_core->grant_guaranteed_first(ctx, owner,  1);   
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_610_predator_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[2];
    if (self < 0 || self > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
    if (is_predator(ctx, self)) {
        ctx->ws.preemptive_level[self] += bonus;
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_695_chance_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || chance <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->seal_skill) {
        g_core->seal_skill(ctx,  self,  opp,  695,
                            true,  false,  1,
                            rounds,  true,
                            -1, EffectScope::ON_STAGE,  false,
                            chance,  false);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_700_first_move_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_second_mover(self)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->pp_reduce) {
        g_core->pp_reduce(ctx, opp, amount);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1217_clear_boost_then_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || times <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->clear_stat_boosts || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }
    g_core->seal_skill(ctx,  self,  opp,  1217,
                        false,  true,  times,
                        0,  false,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
EffectResult effect_936_anomaly_or_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly_id = args.int_args[3];
    const int rounds = args.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    bool applied = false;
    if (roll_skill_percent(*ctx, 936, 0, self, opp, chance) && g_core && g_core->apply_anomaly) {
         
        const auto r = g_core->apply_anomaly(ctx, opp, anomaly_id, random_anomaly_duration(), self);
         
        applied = anomaly_triggered(r);
    }
    if (applied) {
        return EffectResult::kOk;    
    }
    if (rounds > 0 && g_core && g_core->seal_skill) {
        g_core->seal_skill(ctx,  self,  opp,  936,
                            true,  false,  1,
                            rounds,  true,
                            -1, EffectScope::ON_STAGE,  false,
                            100,  false);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1236_punish_attacker(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->register_damage_effect(
        DamagePhase::DETECT,
        self,
        DamageEffectCategory::DETECT,
        [self, start, expire, denom](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;
            }
            const DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != self || damage.attackerId < 0 || damage.attackerId > 1) {
                return;
            }
            if (!damage.isRed || damage.final <= 0) {
                return;    
            }
            const int max_hp = max_hp_of(c, damage.attackerId);
            if (g_core && g_core->deal_pink_damage) {
                g_core->deal_pink_damage(c, damage.attackerId, max_hp / denom,
                                         DamageKind::PERCENT_VALUE, self);
            }
        });
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1237_purge_both_sides(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    for (int side = 0; side <= 1; ++side) {
        if (g_core && g_core->break_round_effects) {
            g_core->break_round_effects(ctx, side);
        }
        if (g_core && g_core->clear_stat_boosts) {
            g_core->clear_stat_boosts_as(ctx, side, args.int_args[0]);    
        }
        if (g_core && g_core->clear_stat_drops) {
            g_core->clear_stat_drops(ctx, side);     
        }
        pp_zero_all(ctx, side);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1222_first_move_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_second_mover(self)) {
        return EffectResult::kOk;    
    }
    ElfPet& pet = ctx->getPet(opp);
     
    std::vector<ChanceOption> candidates;
    for (int i = 0; i < static_cast<int>(pet.skills.size()); ++i) {
        if (pet.skills[i].pp > 0) {
            candidates.push_back({i, 1});
        }
    }
    for (int i = 0; i < count && !candidates.empty(); ++i) {
        const int slot = choose_skill_slot(*ctx, 1222, 0, self, opp, candidates);
         
        (void)g_core->pp_zero_slot(ctx, opp, slot, self);
        candidates.erase(std::find_if(candidates.begin(), candidates.end(),
                                      [slot](const ChanceOption& option) { return option.id == slot; }));
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_499_second_move_next_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[2];
    if (self < 0 || self > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(self)) {
        return EffectResult::kOk;    
    }
     
     
    Effect e(499, 0, self,  1,
             EffectArgs(std::vector<int>{self, 1 - self, bonus}), &effect_move_right_priority_bonus);
    const int start_round = ctx->round_effect_start_round(self, 1, EffectWindowKind::NextRounds);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, self,
                                                  1, start_round);
    ce->source_id_ = 499;
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, self, std::move(ce));
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int k854ThresholdArgIndex = 2;    

EffectResult effect_854_conditional_armor(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count <= k854ThresholdArgIndex) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int threshold = args.int_args[k854ThresholdArgIndex];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int opponent = 1 - self;
     
     
    auto condition = [threshold](BattleContext*, int, int power, bool is_attribute_skill) {
        return !is_attribute_skill && power > threshold;
    };
    ctx->rule_center_.grant_seal(
         self,  -1,  854,
         opponent, SealKind::SEAL_ATTACK,
         1,  0,
         false,               
         EffectScope::ON_STAGE,    
         condition,
         0);             
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int k2490DeityElement = 223;    
constexpr int k2490PriorityBonus = 3;

 
 
 
 
bool weak_priority(BattleContext* ctx, int self, int target, const int atk_elem[2], int bonus) {
    if (!ctx || !atk_elem || self < 0 || self > 1 || target < 0 || target > 1) {
        return false;
    }
    const int* defender_elem = ctx->ws.view_elementalAttributes[target];
    const double restraint = (g_core && g_core->restraint_multiplier)
        ? g_core->restraint_multiplier(atk_elem, defender_elem)
        : 1.0;
    if (!(restraint < 1.0)) {
        return false;    
    }
    if (bonus != 0) {
        ctx->ws.preemptive_level[self] += bonus;
    }
    return true;
}

 
 
 
 
constexpr int k2030PriorityBonus = 1;

EffectResult effect_2030_skill_weak_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int skill_elem[2] = {args.int_args[2], args.int_args[3]};
    weak_priority(ctx, args.int_args[0], args.int_args[1], skill_elem, k2030PriorityBonus);
    return EffectResult::kOk;
}

 
 
 
 
 
 
constexpr int k785PriorityBonus = 2;

EffectResult effect_785_self_weak_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int* self_elem = ctx->ws.view_elementalAttributes[self];
    weak_priority(ctx, self, args.int_args[1], self_elem, k785PriorityBonus);
    return EffectResult::kOk;
}

 
EffectResult effect_2490_weak_reward(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int skill_elem[2] = {args.int_args[2], args.int_args[3]};
    if (!weak_priority(ctx, self, target, skill_elem, k2490PriorityBonus)) {
        return EffectResult::kOk;    
    }
    ctx->ws.skill_element_grant[self][0] = k2490DeityElement;
    ctx->ws.skill_element_grant[self][1] = 0;
    ctx->ws.skill_element_grant_valid[self] = true;
    ctx->ws.force_involve[self] = true;
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int k2501SpecialAttackPerDouble = 260;

EffectResult effect_2501_recalc_on_invalid(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int sp_atk = ctx->getPet(self).numericalProperties[NumericalPropertyIndex::SPECIAL_ATTACK];
     
    const int doublings = sp_atk / k2501SpecialAttackPerDouble;
    int power = static_cast<int>(ctx->ws.skill_power_view[self]);
    if (power < 0) {
        power = 0;    
    }
    for (int i = 0; i < doublings; ++i) {
        power *= 2;
    }
    ctx->ws.skill_power_view[self] = power;    
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_87_restore_all_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    return restore_all_before_cost(ctx, owner, 87);
}


 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kEffect52Ticks = 52;
EffectResult effect_52_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    if (g_core && g_core->seal_skill) {
        g_core->seal_skill(ctx,  owner,  1 - owner,  kEffect52Ticks,
                            true,  true,  1,
                            1,  false,
                            -1, EffectScope::ON_STAGE,  false,
                            100,  false);
    }
    return EffectResult::kOk;
}

EffectResult effect_52_first_move_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    register_round_effect(ctx, State::BATTLE_FIRST_BEFORE_SKILL_HIT, owner, kEffect52Ticks,
                          rounds, {owner, 1 - owner}, &effect_52_tick);
    return EffectResult::kOk;
}


 
    SKILL_EFFECT(2006, effect_skill_2006);  
    SKILL_EFFECT(2000, effect_2000_conditional_priority);       
    SKILL_EFFECT(2126, effect_2126_skill_invalid_compensation);  
    SKILL_EFFECT(999900, effect_xiaoqiang_bixian);             
    SKILL_EFFECT(781, effect_781_zhixu_zhizhu);                
    SKILL_EFFECT(610, effect_610_predator_priority);           
    SKILL_EFFECT(695, effect_695_chance_seal_attribute);       
    SKILL_EFFECT(700, effect_700_first_move_pp);               
    SKILL_EFFECT(1217, effect_1217_clear_boost_then_seal_attack);  
    SKILL_EFFECT(936, effect_936_anomaly_or_seal);             
    SKILL_EFFECT(1236, effect_1236_punish_attacker);           
    SKILL_EFFECT(1237, effect_1237_purge_both_sides);          
    SKILL_EFFECT(1222, effect_1222_first_move_random_pp_zero);  
     
     
    SKILL_EFFECT(2501, effect_2501_recalc_on_invalid);
     
    SKILL_EFFECT(2490, effect_2490_weak_reward);
     
     
    SKILL_EFFECT(854, effect_854_conditional_armor);
    SKILL_EFFECT(785, effect_785_self_weak_priority);
    SKILL_EFFECT(2030, effect_2030_skill_weak_priority);
    SKILL_EFFECT(499, effect_499_second_move_next_priority);   
    SKILL_EFFECT(52, effect_52_first_move_seal);         
 
 
 
 
 
 

 
 
EffectResult effect_797_break_then_heal_block(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    skill_heal::block(ctx, args.int_args[0], 797, rounds, 0);
    return EffectResult::kOk;
}

 
 
EffectResult effect_889_break_then_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
    g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), self);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_39_lower_pp_then_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int percent = args.int_args[2];
    const int drop = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || drop < 0) {
        return EffectResult::kOk;
    }
    ElfPet& pet = ctx->getPet(opp);
    if (roll_skill_percent(*ctx, 39, 0, self, opp, percent)) {
        for (int i = 0; i < 5; ++i) {
            Skills& sk = pet.skills[i];
            if (sk.pp > 0) {
                sk.pp = (sk.pp > drop) ? sk.pp - drop : 0;
            }
        }
    }
     
     
    if (ctx->roundChoice[opp][0] == kActionSelectSkill) {   
        const int chosen = ctx->roundChoice[opp][1];
        if (chosen >= 0 && chosen < 5 && pet.skills[chosen].pp == 0) {
            ctx->suppress_extra_action(opp);
        }
    }
    return EffectResult::kOk;
}

     
    SKILL_EFFECT(797, effect_797_break_then_heal_block);   
    SKILL_EFFECT(889, effect_889_break_then_anomaly);      
    SKILL_EFFECT(87, effect_87_restore_all_pp);          
    SKILL_EFFECT(39, effect_39_lower_pp_then_lock);      

}   
