 
 
 
 
#include "common.h"
#include "ade_fa7053b3_heal.h"
#include "ratio_absorb.h"
#include "round_guard.h"
#include "limited_skill.h"
#include "use_window.h"

#include <any>
#include <utility>

namespace {

EffectResult effect_skill_843(BattleContext* context, const EffectArgs& args) {
    if (!context || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }

    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || bonus == 0) {
        return EffectResult::kOk;
    }

     
     
     
    Effect effect(
        843, 0, self, rounds,
        EffectArgs(std::vector<int>{self, 1 - self, bonus}),
        &effect_move_right_priority_bonus
    );
     
     
     
    const EffectWindowKind window_kind = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind(843)
        : EffectWindowKind::InRounds;
    const int start_round = context->round_effect_start_round(self, rounds, window_kind);
    auto ce = std::make_unique<ContinuousEffect>(
        effect, State::BATTLE_FIRST_MOVE_RIGHT, self, rounds, start_round
    );
    ce->source_id_ = 843;
    context->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, self, std::move(ce));

    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_525_attack_damage_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->register_damage_effect(
        DamagePhase::BLOCK,
        self,
        DamageEffectCategory::BLOCK,
        [self, start, expire, pct](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            DamageSnapshot& damage = c->resolvedDamage;
            if (damage.defenderId != self || !damage.isRed || damage.final <= 0) {
                return;    
            }
             
            if (!roll_skill_percent(*c, 525, 0, self, damage.attackerId, pct)) {
                return;    
            }
            damage.base = damage.afterAdd = damage.afterMul = damage.final = 0;
            damage.addPct = 0;
            damage.mulCoef = 0.0;
        });
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_57_sustain_heal(BattleContext* ctx, const EffectArgs& args);

EffectResult effect_57_sustain_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
    heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

EffectResult effect_57_sustain_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int slot = ctx->executing_skill_slot(self);
     
    if (slot >= 0 && slot < 5 &&
        std::ranges::any_of(ctx->getPet(self).skills[slot].rawEffectRecords,
                            [](const auto& rec) { return rec.effect_id == 1993; })) {
        for (State st : {State::BATTLE_FIRST_ATTACK_DAMAGE, State::BATTLE_SECOND_ATTACK_DAMAGE,
                         State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
            register_window_from_now(ctx, st, self, 57, rounds, {self, 1 - self, denom},
                [](BattleContext* c, const EffectArgs& a) {
                    const int side = a.int_args[0];
                    const bool before = c->currentState == State::BATTLE_FIRST_ATTACK_DAMAGE ||
                                        c->currentState == State::BATTLE_SECOND_ATTACK_DAMAGE;
                     
                    if (before == c->ws.skill_resolution_flags[side].allowAttackDamagePipeline &&
                        executed_skill_this_round(c, side))
                        heal_max_hp_fraction(c, side, a.int_args[2]);
                    return EffectResult::kOk;
                });
        }
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 57, rounds, {self, 1 - self, denom},
                              &effect_57_sustain_heal_tick);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_694_guaranteed_first(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 694, rounds,
                                {self, 1 - self,  9}, [](BattleContext* c, const EffectArgs& a) {
                                    if (!selected_skill_is_attack(c, a.int_args[0])) return EffectResult::kOk;
                                    return effect_set_guaranteed_first(c, a);
                                });
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_776_damage_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 776, rounds,
                          {self, 1 - self,  100}, &effect_set_damage_amp_extra);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_693_damage_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || pct == 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 693, rounds,
                          {self, 1 - self, pct}, &effect_set_damage_amp_extra);
    return EffectResult::kOk;
}

 
 
EffectResult effect_677_drain_boosts_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {    
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->transfer_stat_boosts) {
        g_core->transfer_stat_boosts(ctx,  opp,  self);
    }
    return EffectResult::kOk;
}

EffectResult effect_677_drain_boosts(BattleContext* ctx, const EffectArgs& args) {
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
        register_cast_window<effect_677_drain_boosts_tick>(ctx, st, self, 677, rounds, {self, opp});
    }
    return EffectResult::kOk;
}

 
 
constexpr int kEffect60Ticks = 60;

EffectResult effect_60_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
     
    auto& seen=ctx->getPet(owner).on_stage_storage[66006001];
    if (any_int_or(seen,-1)==ctx->roundCount) return EffectResult::kOk;
    if (g_core && g_core->deal_pink_damage) {
        seen=ctx->roundCount;
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_60_round_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    effect_60_tick(ctx,EffectArgs(std::vector<int>{owner,target,amount}));
     
    if(rounds>1)register_next_rounds_effect(ctx,State::BATTLE_FIRST_MOVE_RIGHT,owner,kEffect60Ticks,
                                            rounds-1,{owner,target,amount},effect_60_tick);
    return EffectResult::kOk;
}

 
constexpr int kEffect77Ticks = 77;

EffectResult effect_77_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, amount);
    }
    return EffectResult::kOk;
}

EffectResult effect_77_round_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || amount <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_FIRST_SKILL_EFFECT, owner, kEffect77Ticks,
                          rounds, {owner, 1 - owner, amount}, &effect_77_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_SKILL_EFFECT, owner, kEffect77Ticks,
                          rounds, {owner, 1 - owner, amount}, &effect_77_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
constexpr int kEffect58Ticks = 58;

EffectResult effect_58_tick_write(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

EffectResult effect_58_must_crit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, kEffect58Ticks,
                          rounds, {owner, 1 - owner}, &effect_58_tick_write);
    return EffectResult::kOk;
}

 
 
 
 
 
constexpr int kEffect86Ticks = 86;

EffectResult effect_86_tick_write(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.attribute_must_miss[owner] = true;
    return EffectResult::kOk;
}

EffectResult effect_86_attribute_miss(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, kEffect86Ticks,
                          rounds, {owner, 1 - owner}, &effect_86_tick_write);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 

 
 
 
EffectResult effect_532_heal_equal_percent_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (ctx->roundCount < args.int_args[3] || !executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    const int healed = heal_max_hp_fraction(ctx, self, denom);
    if (healed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

EffectResult effect_532_heal_equal_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
            return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 532, rounds,
                              {self, opp, denom, ctx->roundCount},
                              &effect_532_heal_equal_percent_tick);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_597_round_drain_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (!used_skill_this_round(ctx, self)) {
        return EffectResult::kOk;
    }
    ratio_absorb::apply(ctx, self, opp, denom);
    return EffectResult::kOk;
}

EffectResult effect_597_round_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_cast_window<effect_597_round_drain_tick>(ctx, st, self, 597, rounds, {self, opp, denom});
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_707_round_heal_double_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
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
    const bool low = ctx->getPet(self).hp < max_hp / std::max(1, low_denom);
    g_core->heal_amount(ctx, self, low ? base * 2 : base);
    return EffectResult::kOk;
}

EffectResult effect_707_round_heal_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int low_denom = args.int_args[4];
    if (self < 0 || self > 1 || rounds <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, self, 707, rounds, {self, 1 - self, denom, low_denom},
                              &effect_707_round_heal_double_tick);
    }
    return EffectResult::kOk;
}


 
    SKILL_EFFECT(843, effect_skill_843);    

     
    SKILL_EFFECT(525, effect_525_attack_damage_immune);         
    SKILL_EFFECT(57, effect_57_sustain_heal);                  
    SKILL_EFFECT(694, effect_694_guaranteed_first);            
    SKILL_EFFECT(776, effect_776_damage_double);               
    SKILL_EFFECT(693, effect_693_damage_up);                   
    SKILL_EFFECT(677, effect_677_drain_boosts);                
    SKILL_EFFECT(58, effect_58_must_crit);               
    SKILL_EFFECT(60, effect_60_round_fixed);             
    SKILL_EFFECT(77, effect_77_round_heal);              
    SKILL_EFFECT(86, effect_86_attribute_miss);          

     
    SKILL_EFFECT(532, effect_532_heal_equal_percent);   
    SKILL_EFFECT(597, effect_597_round_drain);          
    SKILL_EFFECT(707, effect_707_round_heal_double);    

     
     
    EffectResult effect_32_crit_rate_up(BattleContext* ctx, const EffectArgs& args);
    EffectResult effect_408_damage_reduce(BattleContext* ctx, const EffectArgs& args);
    EffectResult effect_426_dodge(BattleContext* ctx, const EffectArgs& args);
     
    EffectResult effect_481_next_rounds_priority(BattleContext* ctx, const EffectArgs& args);
    EffectResult effect_681_next_rounds_must_crit_hit(BattleContext* ctx, const EffectArgs& args);
    EffectResult effect_478_seal_opp_attribute(BattleContext* ctx, const EffectArgs& args);
    EffectResult effect_679_opp_heal_block(BattleContext* ctx, const EffectArgs& args);
    EffectResult effect_125_damage_cap(BattleContext* ctx, const EffectArgs& args);
    SKILL_EFFECT(481, effect_481_next_rounds_priority);   
    SKILL_EFFECT(681, effect_681_next_rounds_must_crit_hit);  
    SKILL_EFFECT(478, effect_478_seal_opp_attribute);     
    SKILL_EFFECT(679, effect_679_opp_heal_block);         
    SKILL_EFFECT(125, effect_125_damage_cap);             
    SKILL_EFFECT(32, effect_32_crit_rate_up);           
    SKILL_EFFECT_AUDITED(408, effect_408_damage_reduce);        
    SKILL_EFFECT(426, effect_426_dodge);                

 
 
 
 
 
 
 
 
 

 
 
EffectResult effect_32_crit_rate_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    ctx->ws.crit_rate_add[args.int_args[0]] = 6.25f;
    return EffectResult::kOk;
}
EffectResult effect_32_crit_rate_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.crit_rate_add[self] = 6.25f;    
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 32, rounds,
                          {self, 1 - self}, &effect_32_crit_rate_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_408_damage_reduce(BattleContext* ctx, const EffectArgs& args) {
    return round_guard::apply<408>(ctx, args, &effect_408_damage_reduce);
}

 
 
EffectResult effect_426_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
     
    ctx->ws.dodge_rate[args.int_args[0]] = args.int_args[2] / 100.0f;
    return EffectResult::kOk;
}
EffectResult effect_426_dodge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = pct / 100.0f;    
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 426, rounds,
                          {self, 1 - self, pct}, &effect_426_dodge_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 

 
EffectResult effect_481_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int priority = args.int_args[2];
    if (self < 0 || self > 1 || priority == 0) {
        return EffectResult::kOk;
    }
    if (!selected_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[self] += priority;
    return EffectResult::kOk;
}
EffectResult effect_481_next_rounds_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int priority = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0 || priority == 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 481, rounds,
                                {self, 1 - self, priority}, &effect_481_priority_tick);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_681_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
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
EffectResult effect_681_must_hit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (!selected_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;
    }
    ctx->ws.must_hit_grant[self] = true;
    return EffectResult::kOk;
}
EffectResult effect_681_next_rounds_must_crit_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 681, rounds,
                                {self, 1 - self}, &effect_681_must_crit_tick);
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 681, rounds,
                                {self, 1 - self}, &effect_681_must_hit_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_478_seal_opp_attribute(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    g_core->seal_skill(ctx,  self,  opp,  478,
                        true,  false,
                        0,  rounds,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
EffectResult effect_679_opp_heal_block(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    skill_heal::block(ctx, 1 - opp, 679, rounds, 0);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_125_damage_cap(BattleContext* ctx, const EffectArgs& args) {
    return round_guard::apply<125>(ctx, args, &effect_125_damage_cap);
}

}   

 
 
namespace {
EffectResult sacrifice_block(BattleContext* ctx, const EffectArgs& a) {
    EFFECT_ARG_GUARD(ctx && a.int_args && a.int_count >= 3 && a.int_args[2] > 0,
                     1576, a, "需要施放方、目标、回合");
    const int s = a.int_args[0];
    skill_heal::block(ctx, s, 1576, a.int_args[2], 0, EffectScope::TEAM);
    ctx->getPet(s).hp = 0;
    g_core->defeat_pet(ctx, s, ctx->on_stage[s], 1-s, DefeatCause::HP_CONSUME);
    return EffectResult::kOk;
}
}
SKILL_EFFECT(1576, sacrifice_block)
