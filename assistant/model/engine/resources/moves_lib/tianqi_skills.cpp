 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"
#include "../sv_9ae2271f.h"
#include "../absorb.h"
#include "../tianqi_runtime.h"
#include <iostream>

namespace {

constexpr int kStarBlessing = static_cast<int>(AbnormalStatusId::StarBlessing);   
constexpr int kStarWisdom = static_cast<int>(AbnormalStatusId::StarWisdom);       
constexpr int kBind = static_cast<int>(AbnormalStatusId::Bind);                   

 
 
 
 
constexpr int kTransformedPower = 180;
EffectResult effect_2210_transform(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args ? args.int_args[0] : -1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const bool ci = g_core->has_active_anomaly(ctx, owner, kStarBlessing);
    const bool zhe = g_core->has_active_anomaly(ctx, owner, kStarWisdom);
    int eff_type = -1;
    if (ci && !zhe) {
        eff_type = static_cast<int>(SkillType::Physical);
    } else if (zhe && !ci) {
        eff_type = static_cast<int>(SkillType::Special);
    } else {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->getPet(owner);
    ctx->ws.skill_type_view[owner] = eff_type;
     
    ctx->ws.skill_element_view[owner][0] = ctx->ws.view_elementalAttributes[owner][0];
    ctx->ws.skill_element_view[owner][1] = ctx->ws.view_elementalAttributes[owner][1];
    ctx->ws.force_involve[owner] = true;    
    ctx->ws.skill_power_view[owner] = kTransformedPower;
    (void)host;
    return EffectResult::kOk;
}

 
EffectResult effect_2207_accelerate(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];    
    if (owner < 0 || owner > 1 || delta <= 0 || !g_core || !g_core->reduce_active_anomaly_rounds) {
        return EffectResult::kOk;
    }
    g_core->reduce_active_anomaly_rounds(ctx, owner, delta);
    return EffectResult::kOk;
}

 
EffectResult effect_2208_dial_power(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int per_dial = args.int_args[2];    
    if (owner < 0 || owner > 1 || per_dial <= 0) {
        return EffectResult::kOk;
    }
     
     
     
    const int dial = tianqi_pub_dial(ctx->plugin_storage, owner);
    const bool returning = tianqi_pub_returning(ctx->plugin_storage, owner);
    ctx->ws.skill_power_view[owner] += per_dial * dial * (returning ? 2 : 1);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2209_dial_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int per_dial = args.int_args[2];    
    if (owner < 0 || owner > 1 || per_dial <= 0) {
        return EffectResult::kOk;
    }
    const int dial = tianqi_pub_dial(ctx->plugin_storage, owner);
    const bool returning = tianqi_pub_returning(ctx->plugin_storage, owner);
    if (dial <= 0) {
        return EffectResult::kOk;
    }
    const int amount = per_dial * dial;
    (void)absorb_hp::take(ctx, owner, 1 - owner, amount,
                          returning ? DamageKind::TRUE_DMG : DamageKind::FIXED);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2218_attach_or_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int status_id = args.int_args[3];
    const int boost = args.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || boost <= 0) {
        return EffectResult::kOk;
    }
     
    if (g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, owner, status_id)) {
         
        if (!g_core->stat_change) {
            return EffectResult::kOk;
        }
        for (int slot = 0; slot < 6; ++slot) {
            g_core->stat_change(ctx, owner, slot, boost);
        }
        return EffectResult::kOk;
    }
     
    if (g_core && g_core->apply_anomaly_raw && (status_id == kStarBlessing || status_id == kStarWisdom)) {
        g_core->apply_anomaly_raw(ctx, owner, status_id, rounds, owner);
    } else if (g_core && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, owner, status_id, rounds, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_802_immune_control(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];    
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    uint64_t mask = 0;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            mask |= (1ULL << id);
        }
    }
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::ANOMALY), ~0ULL, mask,
         rounds, ctx->round_effect_start_round(owner, rounds),  0,
         false, EffectScope::ON_STAGE,  -1,
         0,  802);
    return EffectResult::kOk;
}

 
EffectResult effect_1060_drain_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];    
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->transfer_stat_boosts || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_skill_invalid(owner, opp, ctx->on_stage[owner], 1060, SealKind::SEAL_ATTACK,
                             0, rounds, false, EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    return EffectResult::kOk;
}

 
EffectResult effect_1056_reverse_and_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];    
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_reversal || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
     
    if (g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;
    }
     
    foe_bound::in_rounds(ctx, owner, 1056, SealKind::SEAL_ATTRIBUTE, rounds, true);
    return EffectResult::kOk;
}

 
EffectResult effect_976_break_then_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int times = args.int_args[2];    
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || times <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->break_round_effects || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
     
     
    ctx->rule_center_.grant_seal(owner, ctx->on_stage[owner], 976, opp,
                                 SealKind::SEAL_ATTRIBUTE, times, 0, true, EffectScope::ON_STAGE);
    return EffectResult::kOk;
}

 
EffectResult effect_935_bind_if_higher(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int status_id = args.int_args[2];    
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    ElfPet& other = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (self.hp <= other.hp) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, opp, status_id,  -1, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_773_swap_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    ElfPet& other = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]];
    if (stars66::frostArmor(ctx,opp) || self.hp >= other.hp) {
        return EffectResult::kOk;    
    }
     
     
     
     
     
    const int self_max = std::max(1, self.numericalBase[NumericalPropertyIndex::HP]);
    const int other_max = std::max(1, other.numericalBase[NumericalPropertyIndex::HP]);
    const int new_self = std::min(other.hp, self_max);
    const int new_other = std::min(self.hp, other_max);
    self.hp = new_self;
    other.hp = new_other;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2210, effect_2210_transform);
SKILL_EFFECT(2207, effect_2207_accelerate);
SKILL_EFFECT(2208, effect_2208_dial_power);
SKILL_EFFECT(2209, effect_2209_dial_drain);
SKILL_EFFECT(2218, effect_2218_attach_or_boost);
SKILL_EFFECT(802, effect_802_immune_control);
SKILL_EFFECT(1060, effect_1060_drain_boosts);
SKILL_EFFECT(1056, effect_1056_reverse_and_seal);
SKILL_EFFECT(976, effect_976_break_then_seal);
SKILL_EFFECT(935, effect_935_bind_if_higher);
SKILL_EFFECT(773, effect_773_swap_hp);
