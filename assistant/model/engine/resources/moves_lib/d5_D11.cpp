 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../sv_9ae2271f.h"

namespace {

constexpr int kChaosComponent = 222;             
constexpr int k2561WatcherKeyBase = 990125610;   

 
 
bool target_has_control_anomaly(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return false;
    }
    const auto& ends = ctx->abnormal_status_end_round[target];
    for (std::size_t id = 0; id < ends.size(); ++id) {
        if (ctx->roundCount < ends[id]
            && is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            return true;
        }
    }
    return false;
}

 
EffectResult effect_1038_double_reversal_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int shield_value = args.int_args[2];
    if (owner < 0 || owner > 1 || shield_value <= 0) {
        return EffectResult::kOk;
    }
    bool reversed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lv = ctx->ability_levels[owner][i];
        if (lv >= 0) {
            continue;
        }
        reversed = true;
         
        const int target_lv = std::min(2 * (-lv), 6);
        g_core->stat_change(ctx, owner, i, target_lv - lv);
    }
    if (!reversed) {
        return EffectResult::kOk;    
    }
    ctx->getPet(owner).shield_bank_.add( 0, shield_value,  1038,
                                         0);
    return EffectResult::kOk;
}

 
EffectResult effect_2352_amp_anomaly_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    int amp = pct;
    if (ctx->has_any_active_abnormal_status(target)) {
        amp *= 2;    
    }
    ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
    return EffectResult::kOk;
}

 
EffectResult effect_2496_swap_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = 1 - owner;
    if (owner < 0 || owner > 1 || ctx->ws.resolvedDamage.final != 0) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(opp);
    if (stars66::frostArmor(ctx,opp) || self.hp >= foe.hp) {
        return EffectResult::kOk;    
    }
    const long long self_max = std::max<long long>(
        1, self.numericalBase[NumericalPropertyIndex::HP]);
    const long long foe_max = std::max<long long>(
        1, foe.numericalBase[NumericalPropertyIndex::HP]);
     
    const long long new_self = std::min<long long>(foe.hp, self_max);
    const long long new_foe = std::min<long long>(self.hp, foe_max);
    self.hp = static_cast<int>(std::max<long long>(new_self, 0));
    foe.hp = static_cast<int>(std::max<long long>(new_foe, 0));
     
    if (g_core && g_core->defeat_pet) {
        if (self.hp <= 0) {
            self.hp = 0;
            g_core->defeat_pet(ctx, owner, ctx->on_stage[owner],  opp,
                               DefeatCause::EFFECT);
        }
        if (foe.hp <= 0) {
            foe.hp = 0;
            g_core->defeat_pet(ctx, opp, ctx->on_stage[opp],  owner,
                               DefeatCause::EFFECT);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2496_zero_damage_swap(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 2496, 1, {owner}, &effect_2496_swap_tick);
    }
    return EffectResult::kOk;
}

 
bool carries_2561(const ElfPet& pet) {
    for (const auto& skill : pet.skills) {
        for (const auto& record : skill.rawEffectRecords) {
            if (record.effect_id == 2561) return true;
        }
    }
    return false;
}

void seal_on_entry_2561(BattleContext* ctx, int owner) {
    const int opp = 1 - owner;
    if (!carries_2561(ctx->getPet(owner)) || target_has_control_anomaly(ctx, opp)) return;
    if (g_core && g_core->seal_skill) {
        g_core->seal_skill(ctx, owner, opp, 2561, true, false, 1, 0, true, -1,
                           EffectScope::ON_STAGE, false, 100, false);
    }
}

void carry_2561_strip_and_entry_seal(BattleContext* ctx, int owner, int skill_slot,
                                     int effect_id) {
    (void)skill_slot;
    (void)effect_id;
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
     
    const int key = k2561WatcherKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return;
    }
    ctx->plugin_storage[key] = 1;
     
    for (auto& pet : ctx->seerRobot[owner].elfPets) {
        if (!carries_2561(pet)) continue;
        for (auto& type : pet.elementalAttributes) {
            if (type == kChaosComponent) type = 0;
        }
    }
     
    register_round_effect(ctx, State::OPERATION_ENTER_EXIT_STAGE, owner, 2561, 1, {owner},
        [](BattleContext* c, const EffectArgs& args) {
            seal_on_entry_2561(c, args.int_args[0]);
            return EffectResult::kOk;
        });
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (c && ev.actor == owner) seal_on_entry_2561(c, owner);
        },
        WatcherScope::TEAM);
}

}   

SKILL_EFFECT(1038, effect_1038_double_reversal_shield);
SKILL_EFFECT(2352, effect_2352_amp_anomaly_double);
SKILL_EFFECT(2496, effect_2496_zero_damage_swap);
CARRY_EFFECT(2561, carry_2561_strip_and_entry_seal);
