 
 
 
 
#include "common.h"

namespace {

EffectResult effect_10_ancient_paralysis(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Paralysis);
    return EffectResult::kOk;
}

EffectResult effect_11_ancient_poison(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Poison);
    return EffectResult::kOk;
}

EffectResult effect_12_ancient_burn(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Burn);
    return EffectResult::kOk;
}

EffectResult effect_14_ancient_frostbite(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Frostbite);
    return EffectResult::kOk;
}

EffectResult effect_15_ancient_fear(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Fear);
    return EffectResult::kOk;
}

EffectResult effect_114_ancient_flammable(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Flammable);
    return EffectResult::kOk;
}

 
 
EffectResult effect_48_ancient_pure_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    const int epoch = ctx->round_effect_valid_id[owner];
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 48, rounds, {owner},
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         48,  false, EffectScope::ON_STAGE,
                         0,  48,
                         ImmunityTier::Ancient,
                        [owner, epoch](const BattleContext* c, int) {
                            return c->round_effect_valid_id[owner] == epoch;
                        });
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_191_modern_reflect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    const int epoch = ctx->round_effect_valid_id[owner];
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         191,  false, EffectScope::ON_STAGE,
                         0,  191,
                         ImmunityTier::Modern,
                        [owner, epoch](const BattleContext* c, int) {
                            return c->round_effect_valid_id[owner] == epoch;
                        });
    ctx->rule_center_.grant_reflect(owner,  -1,  191,
                                     owner, rounds, EffectScope::ON_STAGE, 0,
                                    ctx->round_effect_start_round(owner, rounds));
    return EffectResult::kOk;
}

 
static int total_pp(const ElfPet& pet) {
    static constexpr int kUnlimitedPp = 99;
    int sum = 0;
    for (const Skills& s : pet.skills) {
        sum += (s.pp < 0) ? kUnlimitedPp : s.pp;
    }
    return sum;
}

 
 
 
EffectResult effect_2189_pp_higher_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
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
    if (total_pp(ctx->getPet(owner)) <= total_pp(ctx->getPet(target))) {
        return EffectResult::kOk;   
    }
    g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(), owner,
                                  chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_16_ancient_sleep(BattleContext* ctx, const EffectArgs& args) {
    apply_ancient_hit_status(ctx, args, AbnormalStatusId::Sleep);
    return EffectResult::kOk;
}


 

     
    SKILL_EFFECT(10, effect_10_ancient_paralysis);     
    SKILL_EFFECT(11, effect_11_ancient_poison);        
    SKILL_EFFECT(12, effect_12_ancient_burn);          
    SKILL_EFFECT(14, effect_14_ancient_frostbite);     
    SKILL_EFFECT(15, effect_15_ancient_fear);          
    SKILL_EFFECT(114, effect_114_ancient_flammable);   
    SKILL_EFFECT(48, effect_48_ancient_pure_immunity);  
    SKILL_EFFECT(191, effect_191_modern_reflect);      
    SKILL_EFFECT(2189, effect_2189_pp_higher_anomaly);  
    SKILL_EFFECT(16, effect_16_ancient_sleep);          

}   
