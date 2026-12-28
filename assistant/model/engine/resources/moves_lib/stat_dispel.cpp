#include <utils/sbs_rand.h>
 
 
 
#include "common.h"
#include "official_levels.h"

namespace {

 
 
 
 
EffectResult effect_143_reverse_opp_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->stat_boost_reversal) {
        g_core->stat_boost_reversal(ctx, target);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_1960_protect_stat_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) return EffectResult::kOk;
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0 || ctx->getPet(1 - owner).hp > 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::STAT_CLEAR, coverage_all(),  0,
                         rounds,  1960,
                         false, EffectScope::ON_STAGE,
                         0,  1960);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_85_transfer_stat_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->transfer_stat_boosts) {
        g_core->transfer_stat_boosts(ctx,  target,  owner);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1221_reverse_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->stat_reversal
        && g_core->stat_reversal(ctx, owner) == StatReversalResult::REVERSED) {
         
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(), 0,
                             0,  1221,
                             false, EffectScope::ON_STAGE,
                             counts);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_5_change_opp_stat(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    const int code = args.int_args[2];
    const int chance = args.int_args[3];
    const int delta = args.int_args[4];
    if (code < 0 || code >= 6) {
        return EffectResult::kOk;
    }
    const int stat = official_levels::slot[code];
     
    if (chance < 100 && !roll_skill_gate(*ctx, 5, 0, owner, opp, chance, 100,
                                        ChanceSingleton::ConsumeDraw)) {
        return EffectResult::kOk;   
    }
     
     
    if (delta < 0) {
        if (g_core && g_core->stat_drop) {
            g_core->stat_drop(ctx, opp, stat, -delta, owner);
        }
    } else if (g_core && g_core->stat_change) {
        g_core->stat_change(ctx, opp, stat, delta);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1238_all_stats_doubled(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int delta = args.int_args[2];
    const int element = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    const ElfPet& opp_pet = ctx->getPet(opp);
    const bool opp_has_element = opp_pet.elementalAttributes[0] == element
                              || opp_pet.elementalAttributes[1] == element;
    all_stats_up(ctx, self, opp_has_element ? delta : delta * 2);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 

 
 
 
EffectResult effect_3_clear_own_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->clear_stat_drops) {
        g_core->clear_stat_drops(ctx, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_33_clear_opp_boosts(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->clear_stat_boosts) {
        g_core->clear_stat_boosts(ctx, target);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_47_stat_drop_immunity(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) return EffectResult::kOk;
     
    const int epoch = ctx->round_effect_valid_id[owner];
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 47, rounds, {owner},
        [](BattleContext*, const EffectArgs&) { return EffectResult::kOk; });
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                         0,  rounds,
                         47,  false, EffectScope::ON_STAGE,
                         0,  47, ImmunityTier::Modern,
                        [owner, epoch](const BattleContext* c, int) {
                            return c->round_effect_valid_id[owner] == epoch;
                        });
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_180_break_round(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->break_round_effects(ctx, target);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_521_reverse_own_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    (void)g_core->stat_reversal(ctx, owner);
    return EffectResult::kOk;
}

 
 

 
EffectResult effect_885_all_stats_hp_higher(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    const bool doubled = ctx->getPet(self).hp > ctx->getPet(opp).hp;
    all_stats_up(ctx, self, doubled ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
EffectResult effect_946_all_stats_hp_lower(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    const bool doubled = ctx->getPet(self).hp < ctx->getPet(opp).hp;
    all_stats_up(ctx, self, doubled ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
 
EffectResult effect_962_all_stats_no_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    bool has_boost = false;
     
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[self][i] > 0) {
            has_boost = true;
            break;
        }
    }
    all_stats_up(ctx, self, has_boost ? delta : delta * 2);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1001_all_stats_opp_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    bool opp_has_anomaly = false;
    for (int end : ctx->abnormal_status_end_round[opp]) {
        if (end != 0) {
            opp_has_anomaly = true;
            break;
        }
    }
    all_stats_up(ctx, self, opp_has_anomaly ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 

 
EffectResult effect_893_all_stats_full_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    const bool doubled = ctx->getPet(self).hp >= max_hp_of(ctx, self);
    all_stats_up(ctx, self, doubled ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
 
EffectResult effect_911_all_stats_has_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    bool has_boost = false;
     
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[self][i] > 0) {
            has_boost = true;
            break;
        }
    }
    all_stats_up(ctx, self, has_boost ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1283_all_stats_first_move(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int delta = args.int_args[2];
    if (self < 0 || self > 1 || delta == 0) {
        return EffectResult::kOk;
    }
    const bool first = !ctx->is_second_mover(self);
    all_stats_up(ctx, self, first ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1014_all_stats_hp_above_ratio(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int delta = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || delta == 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = max_hp_of(ctx, self);
    const bool doubled = ctx->getPet(self).hp > max_hp / denom;
    all_stats_up(ctx, self, doubled ? delta * 2 : delta);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_585_multi_stat_up(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
     
    static constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        const int stat = kStatMap[i];
        if (delta > 0 && g_core && g_core->stat_change) {
            g_core->stat_change(ctx, self, stat, delta);
        } else if (delta < 0 && g_core && g_core->stat_drop) {
            g_core->stat_drop(ctx, self, stat, -delta, args.int_args[0]);
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_749_chance_all_stats_down(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int n = args.int_args[3];
    if (target < 0 || target > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    if (!roll_skill_percent(*ctx, 749, 0, args.int_args[0], target, chance)) {
        return EffectResult::kOk;
    }
     
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        g_core->stat_drop(ctx, target, i, n, args.int_args[0]);
    }
    return EffectResult::kOk;
}


 
    SKILL_EFFECT(85, effect_85_transfer_stat_boosts);           
    SKILL_EFFECT(1960, effect_1960_protect_stat_boosts);       
    SKILL_EFFECT(143, effect_143_reverse_opp_boosts);          
    SKILL_EFFECT(1221, effect_1221_reverse_immunity);         
    SKILL_EFFECT(5, effect_5_change_opp_stat);               
    SKILL_EFFECT(1238, effect_1238_all_stats_doubled);         
     
    SKILL_EFFECT(3, effect_3_clear_own_drops);           
    SKILL_EFFECT(33, effect_33_clear_opp_boosts);        
    SKILL_EFFECT(47, effect_47_stat_drop_immunity);     
    SKILL_EFFECT(180, effect_180_break_round);          
    SKILL_EFFECT(521, effect_521_reverse_own_drops);    
    SKILL_EFFECT(885, effect_885_all_stats_hp_higher);  
    SKILL_EFFECT(946, effect_946_all_stats_hp_lower);   
    SKILL_EFFECT(962, effect_962_all_stats_no_boost);   
    SKILL_EFFECT(1001, effect_1001_all_stats_opp_anomaly);  
    SKILL_EFFECT(1014, effect_1014_all_stats_hp_above_ratio);  
     
    SKILL_EFFECT(893, effect_893_all_stats_full_hp);      
    SKILL_EFFECT(911, effect_911_all_stats_has_boost);    
    SKILL_EFFECT(1283, effect_1283_all_stats_first_move);  
    SKILL_EFFECT(585, effect_585_multi_stat_up);        
    SKILL_EFFECT(749, effect_749_chance_all_stats_down);  

}   
