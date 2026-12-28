#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../absorb.h"
#include "ade_3d4684ff_shields.h"
#include "use_window.h"
#include "../qiling_runtime.h"

namespace {

 
EffectResult effect_1533_low_damage_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || threshold <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;    
    }
     
    const int dealt = ctx->resolvedDamage.final;
    if (dealt >= threshold) {
        return EffectResult::kOk;    
    }
    const int extra = (threshold - dealt) * 12 / 10;    
    if (extra > 0 && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, target, extra, self);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1534_exile_pp_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int mask = qiling::exile_mask(ctx->plugin_storage, target);
    int chosen = -1;
    if (mask != 0) {
        ChanceOption slots[6];
        std::size_t n = 0;
        for (int slot = 0; slot < 6; ++slot) {
            if (mask & (1 << slot)) {
                slots[n++] = {slot, 1};
            }
        }
        if (n > 0) {
            chosen = choose_skill_slot(*ctx, 1534, 0, owner, target,
                                       std::span<const ChanceOption>{slots, n});
        }
    }
    if (chosen < 0) {
        chosen = ctx->on_stage[target];    
    } else if (ctx->rule_center_.has_off_field_protect(target)) {
        return EffectResult::kOk;    
    }
    for (Skills& sk : ctx->seerRobot[target].elfPets[chosen].skills) {
        if (sk.pp > 0) {
            sk.pp -= 1;
        }
    }
    return EffectResult::kOk;
}

 
SKILL_EFFECT(1533, effect_1533_low_damage_true);
SKILL_EFFECT(1534, effect_1534_exile_pp_drain);

 
 
 

 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_1532_pp_zero_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    int stacks = qiling::shenyin_stacks(ctx->plugin_storage, target);
    ElfPet& opp = ctx->getPet(target);
    std::vector<ChanceOption> candidates;
    for (std::size_t i = 0; i < opp.skills.size(); ++i) {
        if (opp.skills[i].pp > 0) {
            candidates.push_back({static_cast<int>(i), 1});
        }
    }
    for (int n = 0; n < stacks && !candidates.empty(); ++n) {
        const int slot = choose_skill_slot(*ctx, 1532, 0, self, target, candidates);
        if (g_core->pp_zero_slot) {
            g_core->pp_zero_slot(ctx, target, slot, self);    
        }
        candidates.erase(std::find_if(candidates.begin(), candidates.end(),
                                      [slot](const ChanceOption& option) { return option.id == slot; }));
    }
    return EffectResult::kOk;
}

EffectResult effect_1532_shenyin_crit_or_pp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (qiling::shenyin_stacks(ctx->plugin_storage, target) > 0) {
         
        for (const State st : {State::BATTLE_FIRST_SKILL_EFFECT,
                               State::BATTLE_SECOND_SKILL_EFFECT}) {
            Effect e(1532, 0, 0, 0, EffectArgs(std::vector<int>{self, target}),
                     &effect_1532_pp_zero_tick);
            auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                         ctx->roundCount);
            ce->source_id_ = 1532;
            ctx->register_skill_effect(st, self, std::move(ce));
        }
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[self] = true;    
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1536_all_stats_shenyin_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || target < 0 || target > 1 || delta <= 0) {
        return EffectResult::kOk;
    }
    int boost = delta;
    if (qiling::shenyin_stacks(ctx->plugin_storage, target) > 0) {
        boost = delta * 2;    
    }
    all_stats_up(ctx, self, boost);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_600_gender_damage_or_fatigue(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int gender_code = args.int_args[2];
    const int dmg_pct = args.int_args[3];
    const int chance = args.int_args[4];
    const int status = args.int_args[5];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const Gender want = gender_code == 1   ? Gender::MALE
                        : gender_code == 2 ? Gender::FEMALE
                                           : Gender::NONE;
    if (ctx->getPet(target).gender == want) {
        ctx->ws.damage_add_pct[self] += static_cast<float>(dmg_pct);
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 600, 0, self, target, chance) && g_core->apply_anomaly &&
        is_valid_abnormal_status_id(status)) {
        g_core->apply_anomaly(ctx, target, status, random_anomaly_duration(), self);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_847_gain_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int amount = args.int_args[2];
    if (self < 0 || self > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    ctx->getPet(self).shield_bank_.add(ShieldBank::kSoulShieldPriority, amount,
                                        847,  0);
     
    self_shield::expire_on_leave(ctx, self, 847, 847);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_1346_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int up = args.int_args[3];
    const int down = args.int_args[4];
    if (self < 0 || self > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 1346, 0, self, target, chance)) {
        all_stats_up(ctx, self, up);
    } else if (g_core->stat_drop && down > 0) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            g_core->stat_drop(ctx, target, i, down,  self);
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_1346_roundly_stats(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int up = args.int_args[4];
    const int down = args.int_args[5];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1346, rounds,
                          {self, 1 - self, chance, up, down}, &effect_1346_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1440_count_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int counts = args.int_args[2];
    if (self < 0 || self > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(self, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  1440,
                         false, EffectScope::ON_STAGE,
                         counts,  1440);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_971_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    const int low_denom = args.int_args[3];
    if (self < 0 || self > 1 || target < 0 || target > 1 || denom <= 0 || low_denom <= 0) {
        return EffectResult::kOk;
    }
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
    int drain = max_hp_of(ctx, target) / denom;    
    if (drain <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(self).hp * low_denom < max_hp_of(ctx, self)) {
        drain *= 2;    
    }
    (void)absorb_hp::take(ctx, self, target, drain, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

EffectResult effect_971_round_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    if (self < 0 || self > 1 || rounds <= 0 || denom <= 0 || low_denom <= 0) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->executing_skill_slot(self);
    const int origin = slot < 0 ? -1 : ctx->getPet(self).skills[slot].id;
    const std::vector<int> tick_args{self, 1 - self, denom, low_denom, origin};
    register_cast_window<effect_971_tick>(ctx, State::BATTLE_FIRST_SKILL_EFFECT, self, 971, rounds,
                          tick_args);
    register_cast_window<effect_971_tick>(ctx, State::BATTLE_SECOND_SKILL_EFFECT, self, 971, rounds,
                          tick_args);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_984_no_ko_next_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int bonus = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 984,  1,
                                {self, 0, bonus}, &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
SKILL_EFFECT(1532, effect_1532_shenyin_crit_or_pp);        
SKILL_EFFECT(1536, effect_1536_all_stats_shenyin_double);  
SKILL_EFFECT(600, effect_600_gender_damage_or_fatigue);    
SKILL_EFFECT(847, effect_847_gain_shield);                 
SKILL_EFFECT(1346, effect_1346_roundly_stats);             
SKILL_EFFECT(1440, effect_1440_count_anomaly_immune);      
SKILL_EFFECT(971, effect_971_round_drain);                 
SKILL_EFFECT(984, effect_984_no_ko_next_priority);         

}   
