#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
#include "common.h"
#include "counted_damage.h"

namespace {

 
 
 
 
EffectResult effect_497_increasing_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    auto& storage = ctx->getPet(owner).on_stage_storage;
    constexpr int kCounterKey = 497;
    if (!storage.count(kCounterKey)) {
        storage[kCounterKey] = 0;
    }
    int& uses = std::any_cast<int&>(storage[kCounterKey]);
    ++uses;
    int amount = base + step * (uses - 1);
    if (cap > 0 && amount > cap) {
        amount = cap;    
    }
    if (is_predator(ctx, owner)) {
        amount *= 2;     
    }
    if (amount > 0 && g_core && g_core->fixed_damage) {
        g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1287_drain_and_reduction(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int times = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || times <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  target,  owner) <= 0) {
        return EffectResult::kOk;   
    }
     
     
     
    counted_damage::reduce<1287>(ctx, owner, times, pct);
    return EffectResult::kOk;
}

 
EffectResult effect_683_random_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int low = args.int_args[2];
    const int high = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || low < 0 || high < low) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->fixed_damage) {
        const int amt = choose_skill_range(*ctx, 683, 0, owner, target, low, high);   
        g_core->fixed_damage(ctx, target, amt);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1256_low_damage_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int count = args.int_args[4];
    const int pct = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int dmg = ctx->resolvedDamage.final;   
     
    if (dmg >= threshold) return EffectResult::kOk;
    const auto r = g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    if (anomaly_triggered(r)) return EffectResult::kOk;
    if (counted_damage::arm(ctx, owner, 1256, count, pct)) {
        ctx->register_damage_effect(DamagePhase::AMP_EXTRA, owner, DamageEffectCategory::AMP,
            [](BattleContext* c, int side) {
                auto& d = c->resolvedDamage;
                if (d.attackerId != side || !d.isRed || d.isDirect) return;
                if (auto* charge = counted_damage::pending(c, side, 1256)) {
                    --charge->first;
                    d.final = d.final * (100 + charge->second) / 100;
                }
            }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_906_growing_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int base = args.int_args[2];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || base <= 0) {
        return EffectResult::kOk;
    }
    auto& slot = ctx->getPet(self).on_stage_storage[906];
    if (!slot.has_value()) {
        slot = 0;    
    }
    const int used = any_int_or(slot);
    int pct = base + used * step;
    if (cap > 0 && pct > cap) {
        pct = cap;    
    }
    slot = used + 1;
    if (g_core && g_core->deal_pink_damage) {
         
        g_core->deal_pink_damage(ctx, opp, pct, DamageKind::PERCENT, self);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1005_heal_and_equal_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int healed = heal_max_hp_fraction(ctx, self, denom);
    if (healed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1239_heal_or_percent(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom_heal = args.int_args[2];
    const int denom_threshold = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || denom_heal <= 0 || denom_threshold <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const bool below = ctx->getPet(self).hp * denom_threshold < max_hp;    
    const int healed = heal_max_hp_fraction(ctx, self, denom_heal);
    if (below && healed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, self);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_29_fixed_extra(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_43_heal_max_ratio(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, owner);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, max_hp / denom);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_28_lower_opp_hp_ratio(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, target);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, max_hp / denom, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_447_damage_floor(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int floor_value = args.int_args[2];
    if (owner < 0 || owner > 1 || floor_value <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_floor[owner] = floor_value;
    return EffectResult::kOk;
}

 
 
 
 
 
 
 

 
 
 
EffectResult effect_93_chance_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int amount = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 93, 0, owner, target, chance) && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_101_damage_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int dmg = ctx->resolvedDamage.final;    
    if (dmg > 0) {
        g_core->heal_amount(ctx, self, dmg * pct / 100);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult effect_422_percent_of_damage_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int raw = ctx->ws.raw_attack_damage[owner];    
    if (raw <= 0) {
        return EffectResult::kOk;
    }
    const int amount = raw * pct / 100;
    if (amount > 0) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::FIXED, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 

 
 
 
EffectResult effect_450_random_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    if (self < 0 || self > 1 || lo <= 0 || hi < lo) {
        return EffectResult::kOk;
    }
    const int amount = choose_skill_range(*ctx, 450, 0, self, self, lo, hi);
    g_core->heal_amount(ctx, self, amount);
    return EffectResult::kOk;
}


 
    SKILL_EFFECT(1287, effect_1287_drain_and_reduction);        
    SKILL_EFFECT(497, effect_497_increasing_fixed);            
    SKILL_EFFECT(683, effect_683_random_fixed);               
    SKILL_EFFECT(1256, effect_1256_low_damage_boost);         
    SKILL_EFFECT(906, effect_906_growing_percent);             
    SKILL_EFFECT(1005, effect_1005_heal_and_equal_percent);    
    SKILL_EFFECT(1239, effect_1239_heal_or_percent);           
    SKILL_EFFECT(28, effect_28_lower_opp_hp_ratio);      
    SKILL_EFFECT(29, effect_29_fixed_extra);             
    SKILL_EFFECT(43, effect_43_heal_max_ratio);          
    SKILL_EFFECT(447, effect_447_damage_floor);         

     
    SKILL_EFFECT(93, effect_93_chance_fixed);           
    SKILL_EFFECT(101, effect_101_damage_heal);          
    SKILL_EFFECT(422, effect_422_percent_of_damage_fixed);    

     
    SKILL_EFFECT(450, effect_450_random_heal);          

}   

namespace { constexpr int kCharges1287 = counted_damage::key(1287); }
STATE_DISPLAY_FN(kCharges1287, "吸强减伤剩余次数", counted_damage::display)

namespace { constexpr int kCharges1256 = counted_damage::key(1256); }
STATE_DISPLAY_FN(kCharges1256, "低伤补偿增伤剩余次数", counted_damage::display)
