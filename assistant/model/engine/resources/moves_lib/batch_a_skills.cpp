 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "use_window.h"
#include "../absorb.h"
#include "ade_d43d5761_carrier.h"

#include <functional>

namespace {

 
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

 
 
int count_boost_kinds(const BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
constexpr int kOfficialStatToSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_561_arm_first_mover_revive(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core
        || !g_core->register_death_interceptor) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    DeathInterceptor ic;
    ic.source_effect_id = 561;
    ic.owner = owner;
    ic.sees_hp_consume = true;    
    const int slot = ctx->on_stage[owner];
    const int arm_round = ctx->roundCount;
    ic.fn = [owner, slot, arm_round](BattleContext* c, int side, int die_slot, int actor,
                                     DefeatCause cause) -> bool {
        (void)cause;
        if (!c || side != owner || die_slot != slot) {
            return false;
        }
        if (c->roundCount != arm_round) {
            return false;    
        }
        if (actor != 1 - owner) {
            return false;    
        }
        ElfPet& pet = c->seerRobot[side].elfPets[slot];
        pet.hp = std::max(1, pet.numericalBase[NumericalPropertyIndex::HP]);
        return true;    
    };
    g_core->register_death_interceptor(ctx, ic);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_916_anomaly_or_full_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    if (!anomaly_triggered(r)) {
        g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_756_chance_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_842_boost_amp_extra(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (count_boost_kinds(ctx, owner) <= 0) {
        return EffectResult::kOk;    
    }
    return effect_set_damage_amp_extra(ctx, args);
}

 
 
 
EffectResult effect_948_drain_boosts_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->transfer_stat_boosts
        || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int anomaly = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  target,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_595_anomaly_or_stat_vector(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 10 || !g_core || !g_core->apply_anomaly
        || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[4 + i];
        if (delta == 0) {
            continue;
        }
         
         
        if (delta < 0) {
            (void)g_core->stat_drop(ctx, target, kOfficialStatToSlot[i], -delta, owner);
        } else {
            (void)g_core->stat_change(ctx, target, kOfficialStatToSlot[i], delta);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int k1011PendingBase = 990101101;    
constexpr int k1011ArmBase = 990101103;        

EffectResult effect_1011_block_tick_settle(BattleContext* ctx, const EffectArgs& args);

EffectResult effect_1011_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->plugin_storage[k1011ArmBase + self] = start;
    ctx->plugin_storage[k1011PendingBase + self] = 0;

     
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, opp, chance, start, expire, epoch = ctx->round_effect_valid_id[self]](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self || c->round_effect_valid_id[self] != epoch) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || d.attackerId != opp) {
                return;    
            }
            if (!d.isRed || d.isDirect || d.final <= 0) {
                return;    
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            if (!roll_skill_percent(*c, 1011, 0, self, opp, chance)) {
                return;    
            }
            const int taken = d.final;
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
             
            int& slot_ref = [&]() -> int& {
                auto it = c->plugin_storage.find(k1011PendingBase + self);
                if (it == c->plugin_storage.end()) {
                    it = c->plugin_storage.emplace(k1011PendingBase + self, 0).first;
                }
                return std::any_cast<int&>(it->second);
            }();
            slot_ref += taken;
        });

     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, opp, 1011, rounds,
                              {self, opp, start, expire}, &effect_1011_block_tick_settle);
    }
    return EffectResult::kOk;
}

EffectResult effect_1011_block_tick_settle(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int start = args.int_args[2];
    const int expire = args.int_args[3];
    if (bucket_acting_side(ctx) != opp) {
        return EffectResult::kOk;    
    }
    auto it = ctx->plugin_storage.find(k1011PendingBase + self);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second) <= 0) {
        return EffectResult::kOk;
    }
    const int pending = any_int_or(it->second);
    it->second = 0;
    if (ctx->roundCount < start || ctx->roundCount >= expire) {
        return EffectResult::kOk;    
    }
    if (ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].hp > 0) {
        (void)g_core->deal_true_damage(ctx, opp, pending, self);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_495_kill_flush(BattleContext* ctx, const EffectArgs& args) {
     
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core
        || !g_core->has_active_anomaly || !g_core->force_hp_to_zero) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int chance = args.int_args[3];
    const int arm_round = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1
        || arm_round != ctx->roundCount || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    ElfPet& target = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (target.hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core->has_active_anomaly(ctx, opp, anomaly)) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*ctx, 495, 0, owner, opp, chance)) {
        (void)g_core->force_hp_to_zero(ctx, opp, owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_495_paralysis_kill(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, args.int_args[1], args.int_args[2],
                                   args.int_args[3], ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(495, 0, owner, -1, EffectArgs(payload), &effect_495_kill_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 495;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_835_reverse_flush(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->stat_reversal
        || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int arm_round = args.int_args[1];
    if (owner < 0 || owner > 1 || arm_round != ctx->roundCount
        || bucket_acting_side(ctx) != owner) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) == StatReversalResult::REVERSED) {
        g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));
    }
    return EffectResult::kOk;
}

EffectResult effect_835_reverse_own_drops_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->executing_skill_slot(owner);
    if (slot >= 0 && slot < 5 && ctx->getPet(owner).skills[slot].id == 28702) {
        if (g_core->stat_reversal(ctx, owner) == StatReversalResult::REVERSED)
            g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner));
        return EffectResult::kOk;
    }
    const std::vector<int> payload{owner, ctx->roundCount};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(835, 0, owner, -1, EffectArgs(payload), &effect_835_reverse_flush);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 835;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_868_tick_preempt_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[0];
    const int down = args.int_args[2];
    if (target < 0 || target > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[target] -= down;
    return EffectResult::kOk;
}

EffectResult effect_868_clear_boosts_preempt_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int down = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || down <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, target) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, target, 868,
                                 1, {target, 0, down}, &effect_868_tick_preempt_down);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1123_tick_preempt_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[2];
    if (owner < 0 || owner > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

EffectResult effect_1123_drain_boosts_preempt_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0 || bonus <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  target,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1123, rounds,
                                {owner, 0, bonus}, &effect_1123_tick_preempt_up);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_938_all_stats_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int n = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    const int amount = ctx->is_second_mover(owner) ? n : n * 2;    
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, amount, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_731_tick_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (selected_skill_is_attack(ctx, owner)
        && ctx->getPet(owner).skills[ctx->roundChoice[owner][1]].id != args.int_args[1]) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

EffectResult effect_731_crit_next_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!ctx->crit_happened[owner]) {
        return EffectResult::kOk;    
    }
     
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) return EffectResult::kOk;
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 731, rounds,
                                {owner, skills[slot].id}, &effect_731_tick_must_crit);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_982_boost_scaled_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int per_boost = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    const int chance = base + per_boost * count_boost_kinds(ctx, owner);
     
    (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1367_random_anomalies_or_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int count = args.int_args[2];
    const int seal_rounds = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    const RandomAnomalyResult r = g_core->attach_random_anomalies(
        ctx, target, anomaly_pool_all(), count,  100, owner,
        ChanceSource::Skill);
    if (r.landed > 0) {
        return EffectResult::kOk;
    }
     
    (void)g_core->seal_skill(ctx, owner, target,  1367,
                              true,  false,  0,
                              seal_rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1293_count_armor(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int count = args.int_args[2];
    const int up = args.int_count >= 4 ? args.int_args[3] : 0;
    if (self < 0 || self > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    const int grant_id = g_core->seal_skill(
        ctx,  self,  1 - self,  1293,
         false,  true,  count,
         0,  true,
         -1, EffectScope::ON_STAGE,  false,
         100,  true);
    if (grant_id <= 0) {
        return EffectResult::kOk;
    }
    auto watcher_id = std::make_shared<int>(-1);
    *watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_ARMOR_RESOLVED,
        self,
        ctx->roundCount,
        0,       
        false,   
        [self, grant_id, watcher_id, up](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.grant_id != grant_id) {
                return;
            }
            c->event_center_.remove_watcher(*watcher_id);    
            if (!ev.blocked || up <= 0) {
                return;    
            }
            all_stats_up(c, self, up);    
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1655_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->pp_reduce
        || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (args.int_count < 6 || ctx->roundCount < args.int_args[5]) return EffectResult::kOk;
    const int opp_down = args.int_args[3];
    const int self_up = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (opp_down > 0) {
        (void)g_core->pp_reduce(ctx, target, opp_down);
    }
    if (self_up > 0) {
        (void)g_core->pp_restore(ctx, owner, self_up,  false);
    }
    return EffectResult::kOk;
}

EffectResult effect_1655_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    register_window_from_now(ctx, State::BATTLE_OLD_ROUND_END_2, owner, 1655, rounds,
                          {args.int_args[0], args.int_args[1], args.int_args[2],
                           args.int_args[3], args.int_args[4], ctx->roundCount},
                          &effect_1655_round_end_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_2009_conditional_seal_attribute(BattleContext* ctx,
                                                    const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    (void)g_core->seal_skill(ctx, owner, target,  2009,
                              true,  false,  0,
                              rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_2274_restore_pp_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->pp_restore
        || !g_core->fixed_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_point = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || per_point <= 0) {
        return EffectResult::kOk;
    }
    int deficit = 0;
    for (const Skills& s : ctx->getPet(owner).skills) {
        if (s.maxPP > 0 && s.pp >= 0 && s.pp < s.maxPP) {
            deficit += s.maxPP - s.pp;
        }
    }
    if (deficit <= 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->pp_restore(ctx, owner,  999,  false);
    (void)absorb_hp::take(ctx, owner, target, deficit * per_point, DamageKind::FIXED);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(561, effect_561_arm_first_mover_revive);
SKILL_EFFECT(916, effect_916_anomaly_or_full_heal);
SKILL_EFFECT(756, effect_756_chance_anomaly);
SKILL_EFFECT(842, effect_842_boost_amp_extra);
SKILL_EFFECT(948, effect_948_drain_boosts_anomaly);
SKILL_EFFECT(595, effect_595_anomaly_or_stat_vector);
SKILL_EFFECT(1011, effect_1011_window);
SKILL_EFFECT(495, effect_495_paralysis_kill);
SKILL_EFFECT(835, effect_835_reverse_own_drops_heal);
SKILL_EFFECT(868, effect_868_clear_boosts_preempt_down);
SKILL_EFFECT(1123, effect_1123_drain_boosts_preempt_up);
SKILL_EFFECT(938, effect_938_all_stats_down);
SKILL_EFFECT(731, effect_731_crit_next_must_crit);
SKILL_EFFECT(982, effect_982_boost_scaled_anomaly);
SKILL_EFFECT(1367, effect_1367_random_anomalies_or_seal);
SKILL_EFFECT(1293, effect_1293_count_armor);
SKILL_EFFECT(1655, effect_1655_window);
SKILL_EFFECT(2009, effect_2009_conditional_seal_attribute);
SKILL_EFFECT(2274, effect_2274_restore_pp_drain);
