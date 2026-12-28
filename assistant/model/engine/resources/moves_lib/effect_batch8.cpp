#include <utils/sbs_rand.h>
#include "ade_fa7053b3_heal.h"
#include "foe_bound.h"
#include "round_guard.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "use_window.h"

namespace {

 
 
 
 
inline void register_once_this_round(BattleContext* ctx, State trigger, int owner, int effect_id,
                                     std::vector<int> ints, EffectFn fn) {
    if (!ctx || owner < 0 || owner > 1 || !fn) {
        return;
    }
    Effect e(effect_id, 0, owner,  1, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner,  1,
                                                 ctx->roundCount);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
}

 
 
 
inline bool has_anomaly_active(BattleContext* ctx, int side, int status_id) {
    return ctx && side >= 0 && side <= 1 && status_id >= 0
        && status_id < kOfficialAbnormalStatusSlotCount
        && ctx->roundCount < ctx->abnormal_status_end_round[side][status_id];
}

 
 
 

 
 
EffectResult effect_37_low_hp_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int mult = args.int_args[3];
    if (self < 0 || self > 1 || denom <= 0 || mult <= 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(self).hp < max_hp_of(ctx, self) / denom) {
        auto& view = ctx->ws.skill_power_view[self];
        if (view.value > 0) {
            view = view.value * mult;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_645_low_hp_power(BattleContext* ctx, const EffectArgs& args) {
    return effect_37_low_hp_power(ctx, args);
}

 
 
 
EffectResult effect_88_chance_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int chance = args.int_args[2];
    const int mult = args.int_args[3];
    if (self < 0 || self > 1 || mult <= 1) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 88, 0, self, args.int_args[1], chance)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[self];
    if (view.value > 0) {
        view = view.value * mult;
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_925_full_hp_power_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(self).hp >= max_hp_of(ctx, self)) {
        auto& view = ctx->ws.skill_power_view[self];
        if (view.value > 0) {
            view = view.value * (100 + pct) / 100;
        }
    }
    return EffectResult::kOk;
}

 
 
 

 
 
EffectResult effect_466_heal_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    g_core->heal_amount(ctx, owner, amount);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_467_status_conditional_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int status = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0
        || !is_valid_abnormal_status_id(status)) {
        return EffectResult::kOk;
    }
    if (!has_anomaly_active(ctx, target, status)) {
        return EffectResult::kOk;
    }
    g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1084_fixed_double_on_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    const int final_amount = ctx->has_any_active_abnormal_status(target) ? amount * 2 : amount;
    g_core->deal_pink_damage(ctx, target, final_amount, DamageKind::FIXED, owner);
    return EffectResult::kOk;
}

 
 
 

 
 
EffectResult effect_463_damage_reduce(BattleContext* ctx, const EffectArgs& args) {
    return round_guard::apply<463, 1800030>(ctx, args, &effect_463_damage_reduce);
}

 
 
 
 
 
EffectResult effect_54_damage_fraction_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int divisor = args.int_args[2];
    if (divisor <= 1) return EffectResult::kOk;
     
    if (100 % divisor != 0) {
        const int epoch = ctx->round_effect_valid_id[1 - self], round = ctx->roundCount;
        ctx->register_damage_effect(DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
            [epoch, round, divisor](BattleContext* b, int defender) {
                auto& d = b->resolvedDamage;
                if (d.isRed && d.defenderId == defender && b->roundCount == round &&
                    b->round_effect_valid_id[d.attackerId] == epoch)
                    d.reduce_extra_fraction(divisor - 1, divisor);
            }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
        return EffectResult::kOk;
    }
    const int pct = 100 - 100 / divisor;
    int(&slots)[4] = ctx->ws.damage_reduce_mul[self];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = pct;
            break;
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_54_damage_fraction(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int divisor = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || divisor <= 1) {
        return EffectResult::kOk;
    }
     
     
    const int target = 1 - self;
    const int start = ctx->round_effect_start_round(self, rounds);
    const std::vector<int> args54{self, target, divisor};
    if (start == ctx->roundCount) {
        ctx->ws.count_round_slots(target, -1);
        effect_54_damage_fraction_tick(ctx, EffectArgs(args54));
        ctx->ws.count_round_slots(target, 1);
    }
    foe_bound::round(ctx, self, State::BATTLE_ROUND_START, 54, rounds, start,
                     args54, &effect_54_damage_fraction_tick);
    return EffectResult::kOk;
}

 
 
 

 
 
 
 
 
EffectResult effect_927_heal_low_pink_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const bool low = 1LL * ctx->getPet(self).hp * low_denom < max_hp;
    const int healed = heal_max_hp_fraction(ctx, self, denom);
    if (low && healed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

EffectResult effect_927_heal_low_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 927, rounds,
                              {self, opp, denom, low_denom}, &effect_927_heal_low_pink_tick);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1065_heal_pink_double_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const int base = max_hp / denom;
    if (base <= 0 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const bool low = 1LL * ctx->getPet(self).hp * std::max(1, low_denom) < max_hp;
    const int before = ctx->getPet(self).hp;
    g_core->heal_amount(ctx, self, low ? base * 2 : base);
    const int healed = ctx->getPet(self).hp - before;
    if (healed > 0 && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

EffectResult effect_1065_heal_pink_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_cast_window<effect_1065_heal_pink_double_tick>(ctx, st, self, 1065, rounds,
                              {self, opp, denom, low_denom});
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1067_heal_or_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    const int drain_denom = args.int_args[4];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    if (1LL * ctx->getPet(self).hp * low_denom < max_hp) {
        if (g_core && g_core->drain_hp) {
            g_core->drain_hp(ctx,  self,  opp, drain_denom);
        }
        return EffectResult::kOk;
    }
    heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

EffectResult effect_1067_heal_or_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    const int drain_denom = args.int_args[5];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || denom <= 0
        || drain_denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 1067, rounds,
                              {self, opp, denom, low_denom, drain_denom},
                              &effect_1067_heal_or_drain_tick);
    }
    return EffectResult::kOk;
}

 
 
 

 
 
 
 
EffectResult effect_583_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    if (opp < 0 || opp > 1 || count <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& opp_pet = ctx->getPet(opp);
    std::vector<int> candidates;
    for (int i = 0; i < static_cast<int>(opp_pet.skills.size()); ++i) {
        if (opp_pet.skills[static_cast<std::size_t>(i)].pp > 0) {
            candidates.push_back(i);
        }
    }
    for (int k = 0; k < count && !candidates.empty(); ++k) {
        const int pick = choose_skill_range(*ctx, 583, 0, 1 - opp, opp, 0, static_cast<int>(candidates.size()) - 1);
        (void)g_core->pp_zero_slot(ctx, opp, candidates[static_cast<std::size_t>(pick)],  1 - opp);
        candidates.erase(candidates.begin() + pick);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_444_pp_shift(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->pp_reduce) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    g_core->pp_reduce(ctx, opp,  1);    
     
    const auto st = acting_side_is_first(ctx) ? State::BATTLE_FIRST_AFTER_ACTION
                                               : State::BATTLE_SECOND_AFTER_ACTION;
    register_once_this_round(ctx, st, owner, 444, {owner},
        [](BattleContext* c, const EffectArgs& a) {
            g_core->pp_restore(c, a.int_args[0], 1, false);
            return EffectResult::kOk;
        });
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_425_random_stat_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    const int levels = std::abs(args.int_args[3]);
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || count <= 0 || levels <= 0
        || !g_core->stat_drop || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    std::vector<int> pool;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        pool.push_back(i);
    }
    for (int k = 0; k < count && !pool.empty(); ++k) {
        const int pick = choose_skill_range(*ctx, 425, 0, owner, opp, 0, static_cast<int>(pool.size()) - 1);
        const int stat = pool[static_cast<std::size_t>(pick)];
        pool.erase(pool.begin() + pick);
        g_core->stat_drop(ctx, opp, stat, levels, owner);       
        g_core->stat_change(ctx, owner, stat, levels);          
    }
    return EffectResult::kOk;
}

 
 
 

 
 
EffectResult effect_570_count_attack_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
     
    g_core->seal_skill(ctx, owner, 1 - owner, 570, false, true, counts, 0,
                       true, -1, EffectScope::ON_STAGE, false, 100, false);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_980_first_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || !acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
    g_core->seal_skill(ctx,  self,  opp,  980,
                        true,  false,
                        1,  1,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_470_hit_anomaly_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    if (!executed_skill_is_attack(ctx, self)
        || !roll_skill_percent(*ctx, 470, 0, self, opp, chance)) {
        return EffectResult::kOk;
    }
    g_core->apply_anomaly(ctx, opp, anomaly, random_anomaly_duration(), self);
    return EffectResult::kOk;
}

EffectResult effect_470_hit_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
    effect_470_hit_anomaly_tick(ctx, EffectArgs(std::vector<int>{self, opp, chance, anomaly}));
     
    for (State st : {State::BATTLE_FIRST_ON_SKILL_HIT, State::BATTLE_SECOND_ON_SKILL_HIT}) {
        register_round_effect(ctx, st, self, 470, rounds,
                              {self, opp, chance, anomaly}, &effect_470_hit_anomaly_tick);
    }
    return EffectResult::kOk;
}

 
 
 

 
EffectResult effect_batch8_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[self] = true;
    return EffectResult::kOk;
}

 
EffectResult effect_945_break_then_full_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->break_round_effects || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    g_core->heal_amount(ctx, self, max_hp_of(ctx, self));
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1224_break_then_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1224, rounds,
                                {self, 1 - self}, &effect_batch8_must_crit_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_batch8_amp_extra_tick(BattleContext* ctx, const EffectArgs& args) {
    return effect_set_damage_amp_extra(ctx, args);
}

 
 
 
EffectResult effect_913_break_then_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 913,  1,
                                {self, 1 - self, pct}, &effect_batch8_amp_extra_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1124_break_then_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || pct == 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1124, rounds,
                                {self, 1 - self, pct}, &effect_batch8_amp_extra_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_485_clear_then_full_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->clear_stat_boosts || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }
    g_core->heal_amount(ctx, self, max_hp_of(ctx, self));
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_905_clear_then_heal_block(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }
    skill_heal::block(ctx, self, 905, rounds, 0);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1220_clear_then_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1220, rounds,
                                {self, 1 - self}, &effect_batch8_must_crit_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1199_drain_then_heal_block(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  self) <= 0) {
        return EffectResult::kOk;
    }
    skill_heal::block(ctx, self, 1199, rounds, 0);
    return EffectResult::kOk;
}

 
 
 

 
 
 
EffectResult effect_81_must_hit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1 || !selected_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;
    }
    ctx->ws.must_hit_grant[self] = true;
    return EffectResult::kOk;
}

EffectResult effect_81_next_rounds_must_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 81, rounds,
                                {self, 1 - self}, &effect_81_must_hit_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_582_bridge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 582, rounds,
                                {self, 1 - self}, &effect_batch8_must_crit_tick);
    return EffectResult::kOk;
}

EffectResult effect_582_undeathed_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_once_this_round(ctx, st, self, 582, {self, opp, rounds},
                                 &effect_582_bridge_tick);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1048_anomaly_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    if (!ctx->has_any_active_abnormal_status(opp)) {
        return EffectResult::kOk;
    }
    return effect_set_damage_amp_extra(ctx, args);
}

 
 
 
 
 
EffectResult effect_1356_crit_percent_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const DamageSnapshot& damage = ctx->resolvedDamage;
    if (!damage.isCrit || damage.attackerId != self || damage.defenderId != opp
        || damage.final <= 0) {
        return EffectResult::kOk;    
    }
    g_core->deal_pink_damage(ctx, opp, max_hp_of(ctx, opp) / denom, DamageKind::PERCENT_VALUE,
                             self);
    return EffectResult::kOk;
}

EffectResult effect_1356_crit_percent_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_once_this_round(ctx, st, self, 1356, {self, opp, denom},
                                 &effect_1356_crit_percent_tick);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_849_pre_damage_stat_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    if (!used_skill_this_round(ctx, self) || count <= 0) {
        return EffectResult::kOk;
    }
    const bool attack_phase = ctx->currentState == State::BATTLE_FIRST_ATTACK_DAMAGE ||
                              ctx->currentState == State::BATTLE_SECOND_ATTACK_DAMAGE;
    if (attack_phase != ctx->ws.skill_resolution_flags[self].allowAttackDamagePipeline)
        return EffectResult::kOk;
    std::vector<int> pool;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        pool.push_back(i);
    }
    for (int k = 0; k < count && !pool.empty(); ++k) {
        const int pick = choose_skill_range(*ctx, 849, 0, self, opp, 0, static_cast<int>(pool.size()) - 1);
        const int stat = pool[static_cast<std::size_t>(pick)];
        pool.erase(pool.begin() + pick);
        if (g_core->stat_drop(ctx, opp, stat, 1, self) == StatDropResult::SUCCESS) {
            g_core->stat_change(ctx, self, stat, 1);
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_849_pre_damage_stat_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int count = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || count <= 0) {
        return EffectResult::kOk;
    }
     
     
    for (State st : {State::BATTLE_FIRST_ATTACK_DAMAGE, State::BATTLE_SECOND_ATTACK_DAMAGE,
                     State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 849, rounds,
                              {self, opp, count}, &effect_849_pre_damage_stat_drain_tick);
    }
    return EffectResult::kOk;
}

 
     
    SKILL_EFFECT(37, effect_37_low_hp_power);             
    SKILL_EFFECT(645, effect_645_low_hp_power);           
    SKILL_EFFECT(88, effect_88_chance_power);             
    SKILL_EFFECT(925, effect_925_full_hp_power_up);       
     
    SKILL_EFFECT(466, effect_466_heal_fixed);             
    SKILL_EFFECT(467, effect_467_status_conditional_fixed);  
    SKILL_EFFECT(1084, effect_1084_fixed_double_on_anomaly);  
     
    SKILL_EFFECT_AUDITED(463, effect_463_damage_reduce);          
    SKILL_EFFECT(54, effect_54_damage_fraction);          
     
    SKILL_EFFECT(927, effect_927_heal_low_pink);          
    SKILL_EFFECT(1065, effect_1065_heal_pink_double);     
    SKILL_EFFECT(1067, effect_1067_heal_or_drain);        
     
    SKILL_EFFECT(583, effect_583_random_pp_zero);         
    SKILL_EFFECT(444, effect_444_pp_shift);               
    SKILL_EFFECT(425, effect_425_random_stat_drain);      
     
    SKILL_EFFECT(570, effect_570_count_attack_immunity);  
    SKILL_EFFECT(980, effect_980_first_seal_attribute);   
    SKILL_EFFECT(470, effect_470_hit_anomaly_window);     
     
    SKILL_EFFECT(945, effect_945_break_then_full_heal);   
    SKILL_EFFECT(1224, effect_1224_break_then_must_crit);  
    SKILL_EFFECT(913, effect_913_break_then_damage_up);   
    SKILL_EFFECT(1124, effect_1124_break_then_damage_up);  
    SKILL_EFFECT(485, effect_485_clear_then_full_heal);   
    SKILL_EFFECT(905, effect_905_clear_then_heal_block);  
    SKILL_EFFECT(1220, effect_1220_clear_then_must_crit);  
    SKILL_EFFECT(1199, effect_1199_drain_then_heal_block);  
     
    SKILL_EFFECT(81, effect_81_next_rounds_must_hit);     
    SKILL_EFFECT(582, effect_582_undeathed_must_crit);    
    SKILL_EFFECT(1048, effect_1048_anomaly_damage_up);    
    SKILL_EFFECT(1356, effect_1356_crit_percent_damage);  
    SKILL_EFFECT(849, effect_849_pre_damage_stat_drain);  

}   
