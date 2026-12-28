 
 
 
 
#include "common.h"
#include "sv_9ae2271f_counter.h"
#include "../sv_9ae2271f.h"
#include "official_levels.h"
#include "counted_damage.h"

namespace {

EffectResult effect_skill_4(BattleContext* context, const EffectArgs& args) {
    if (!context || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }

    int attacker_id = args.int_args[0];
    if (attacker_id < 0 || attacker_id > 1) {
        return EffectResult::kOk;
    }

    int stat_index = args.int_args[2];
    int probability = args.int_args[3];
    int level_change = args.int_args[4];

    if (stat_index < 0 || stat_index >= 6) {
        return EffectResult::kOk;
    }

    if (!roll_skill_percent(*context, 4, 0, attacker_id, attacker_id, probability)) {
        return EffectResult::kOk;
    }

    if (g_core && g_core->stat_change) {
        g_core->stat_change(context, attacker_id, official_levels::slot[stat_index], level_change);
    }

    return EffectResult::kOk;
}

 








EffectResult effect_skill_6(BattleContext* context, const EffectArgs& args) {
    if (!context || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }

    int attacker_id = args.int_args[0];   
    int divisor = args.int_args[2];

    if (attacker_id < 0 || attacker_id > 1 || divisor <= 0) {
        return EffectResult::kOk;
    }

    const DamageSnapshot& damage = context->resolvedDamage;
    if (damage.final <= 0) {
        return EffectResult::kOk;
    }

    const int recoil = std::max(1, damage.final / divisor);
     
     
    if (g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(context, attacker_id, recoil, DamageKind::FIXED, -1);
    }
    return EffectResult::kOk;
}

 









EffectResult effect_skill_7(BattleContext* context, const EffectArgs& args) {
    if (!context || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }

    int attacker_id = args.int_args[0];
    int target_id = args.int_args[1];

    if (attacker_id < 0 || attacker_id > 1 || target_id < 0 || target_id > 1) {
        return EffectResult::kOk;
    }

    ElfPet& attacker = context->seerRobot[attacker_id].elfPets[context->on_stage[attacker_id]];
    ElfPet& target = context->seerRobot[target_id].elfPets[context->on_stage[target_id]];

     
    if (stars66::frostArmor(context,target_id) || target.hp <= attacker.hp) {
        return EffectResult::kOk;
    }

     
     
     
     
     
    const int diff = target.hp - attacker.hp;
    if (g_core && g_core->deal_true_damage) {
        g_core->deal_true_damage(context, target_id, diff, attacker_id);
    }
    return EffectResult::kOk;
}

 










EffectResult effect_skill_8(BattleContext* context, const EffectArgs& args) {
    if (!context || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }

    int attacker_id = args.int_args[0];
    int target_id = args.int_args[1];

    if (attacker_id < 0 || attacker_id > 1 || target_id < 0 || target_id > 1) {
        return EffectResult::kOk;
    }

    const ElfPet& target = context->seerRobot[target_id].elfPets[context->on_stage[target_id]];

    DamageSnapshot& damage = context->resolvedDamage;
    if (damage.final >= target.hp) {
         
        damage.final = std::max(0, target.hp - 1);
    }

    return EffectResult::kOk;
}

 
 
 
EffectResult effect_22_fatigue(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int rounds = args.int_args[3] > 0 ? args.int_args[3] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 22, 0, owner, target, chance)) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, target, static_cast<int>(AbnormalStatusId::Fatigue),
                              rounds, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
bool damage_guard_suppressed(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return true;    
    }
    constexpr int kBits = (1 << static_cast<int>(DamageEffectCategory::BLOCK))
                        | (1 << static_cast<int>(DamageEffectCategory::DETECT));
    return (ctx->getPet(owner).damage_suppress_mask & kBits) != 0;
}

 
 
 
 
 
 
 
 
 
 
EffectResult effect_34_reflect_taken_red(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int mult = args.int_args[2];
    if (owner < 0 || owner > 1 || mult <= 0) {
        return EffectResult::kOk;
    }
     
    if (ade_afa3e96e::attack(ctx,owner)) {
        counter66::arm(ctx,owner,checked_pct_mul(counter66::received(ctx,owner),
                                                100*(mult-1),"克制反击"));
        return EffectResult::kOk;
    }
     
    if (damage_guard_suppressed(ctx, owner)) {
        return EffectResult::kOk;
    }
    const DamageSnapshot& damage = ctx->resolvedDamage;
     
    if (damage.defenderId != owner || damage.attackerId < 0 || damage.attackerId > 1
        || !damage.isRed || damage.final <= 0) {
        return EffectResult::kOk;    
    }
    const int reflect = damage.final * mult;
    ElfPet& attacker_pet = ctx->getPet(damage.attackerId);
    attacker_pet.hp -= reflect;
    if (attacker_pet.hp < 0) {
        attacker_pet.hp = 0;
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
void arm_immunity_reflect_true(BattleContext* ctx, int self, int count, bool refresh) {
    if (!ctx || self < 0 || self > 1 || count <= 0) {
        return;
    }
    if (refresh && !counted_damage::arm(ctx, self, 816, count, 0)) return;
    ctx->register_damage_effect(
        DamagePhase::BLOCK, self, DamageEffectCategory::BLOCK,
        [self, refresh, remaining = count](BattleContext* c, int bucket_owner) mutable {
            if (!c || bucket_owner != self || remaining <= 0) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            const int attacker = d.attackerId;
            const int immune_amount = d.final;    
            if (attacker < 0 || attacker > 1) {
                return;
            }
            if (refresh) {
                auto* charge = counted_damage::pending(c, self, 816);
                if (!charge) return;
                --charge->first;
            } else {
                --remaining;
            }
             
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
             
            if (g_core && g_core->deal_true_damage) {
                g_core->deal_true_damage(c, attacker, immune_amount, self);
            }
        });
}

EffectResult effect_816_immunity_reflect_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int count = args.int_args[2] > 0 ? args.int_args[2] : 1;
    arm_immunity_reflect_true(ctx, self, count, true);
    return EffectResult::kOk;
}

 
EffectResult effect_2360_immunity_reflect_true(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count<3) return EffectResult::kOk;
    const int self=args.int_args[0], target=1-self;
    bool success=false;
    for(int side:{self,target}){
        success |= g_core->clear_stat_boosts_as(ctx,side,self)>0;
        success |= g_core->clear_stat_drops(ctx,side)>0;
        auto& pet=ctx->getPet(side);
        int amount=pet.shield_bank_.total()+pet.hood_bank_.total();
        if(amount>0){
            pet.shield_bank_.clear();
            pet.hood_bank_.clear();
            ctx->event_center_.emit(BattleEvent{EventType::EVENT_SHIELD_BROKEN,self,side,amount});
            success=true;
        }
    }
    if(success){
        g_core->deal_pink_damage(ctx,target,max_hp_of(ctx,target)*args.int_args[2]/100,
                                 DamageKind::PERCENT_VALUE,self);
        arm_immunity_reflect_true(ctx,self,1,false);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_35_punishment_placeholder(BattleContext* ctx, const EffectArgs& args) {
    (void)ctx;
    (void)args;
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
EffectResult effect_31_combo_noop(BattleContext*  , const EffectArgs&  ) {
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_40_first_power_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1 || !acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[self];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_30_second_power_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1 || acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
    auto& view = ctx->ws.skill_power_view[self];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_9_growing_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int inc = args.int_args[2];
    const int max_power = args.int_args[3];
    const int skill_id = args.int_args[4];
    if (self < 0 || self > 1 || inc <= 0 || skill_id <= 0) {
        return EffectResult::kOk;
    }
    const int kLastKey = 900000 + self * 3;     
    const int kCntKey = kLastKey + 2;
    const int seq_now = ctx->skill_use_seq[self];
    int last_seq = -1;
    int last_skill = -1;
    int count = 0;
    if (ctx->plugin_storage.count(kLastKey)) {
        last_seq = any_int_or(ctx->plugin_storage[kLastKey]);
        last_skill = any_int_or(ctx->plugin_storage[kLastKey + 1]);
        count = any_int_or(ctx->plugin_storage[kCntKey]);
    }
    const bool consecutive = (last_seq >= 0 && seq_now == last_seq + 1
                              && last_skill == skill_id);
    count = consecutive ? count + 1 : 1;
    ctx->plugin_storage[kLastKey] = seq_now;
    ctx->plugin_storage[kLastKey + 1] = skill_id;
    ctx->plugin_storage[kCntKey] = count;
    const int bonus = inc * (count - 1);    
    auto& view = ctx->ws.skill_power_view[self];
    if (bonus > 0 && view.value >= 0) {
        view = std::min(view.value + bonus, max_power);
    }
    return EffectResult::kOk;
}


 
     
    SKILL_EFFECT_AUDITED(4, effect_skill_4);
     
     
     
    SKILL_EFFECT(6, effect_skill_6);    
    SKILL_EFFECT(7, effect_skill_7);    
    SKILL_EFFECT(8, effect_skill_8);    
    SKILL_EFFECT(22, effect_22_fatigue);                 
     
    SKILL_EFFECT(34, effect_34_reflect_taken_red);       
    SKILL_EFFECT(35, effect_35_punishment_placeholder);  
    SKILL_EFFECT(816, effect_816_immunity_reflect_true);  
    SKILL_EFFECT(2360, effect_2360_immunity_reflect_true);  

     
    SKILL_EFFECT(31, effect_31_combo_noop);             
    SKILL_EFFECT(40, effect_40_first_power_double);     
    SKILL_EFFECT(30, effect_30_second_power_double);    
    SKILL_EFFECT(9, effect_9_growing_power);            

}   

namespace { constexpr int kCharges816 = counted_damage::key(816); }
STATE_DISPLAY_FN(kCharges816, "免伤反击剩余次数", counted_damage::display)
