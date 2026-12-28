 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

 
EffectResult effect_794_break_then_block_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
     
     
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
         rounds, ctx->round_effect_start_round(owner, rounds),  0,  false,
        EffectScope::ON_STAGE,  -1,  0,
         794);
    return EffectResult::kOk;
}

 
EffectResult effect_1882_next_pet_block(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (owner < 0 || owner > 1 || counts <= 0 || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
     
    const int side = anomaly == static_cast<int>(AbnormalStatusId::Resolution) ? owner : 1 - owner;
    limited_skill::watch(ctx, owner, 1882, EventType::EVENT_ENTER_STAGE, WatcherScope::TEAM, 0,
        [owner, side, counts, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner) return false;
            c->grant_immunity(owner, ImmunityType::DAMAGE, coverage_all(), 0, 0, 0, false,
                              EffectScope::ON_STAGE, counts, 1882);
            g_core->apply_anomaly_checked(c, side, anomaly, random_anomaly_duration(), owner,
                                          chance, ChanceSource::Skill);
            return true;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_49_shield_value(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int value = args.int_args[2];
    if (owner < 0 || owner > 1 || value <= 0) {
        return EffectResult::kOk;
    }
     
     
    ctx->getPet(owner).shield_bank_.add( 0, value,  49,
                                         0);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(794, effect_794_break_then_block_window)
SKILL_EFFECT(1882, effect_1882_next_pet_block)
SKILL_EFFECT(49, effect_49_shield_value)
