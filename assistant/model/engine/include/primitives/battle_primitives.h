#include <utils/sbs_rand.h>
#ifndef BATTLE_PRIMITIVES_H
#define BATTLE_PRIMITIVES_H

#include <effects/effect.h>
#include <effects/rule_center.h>   
#include <effects/spirit_lifecycle.h>   
#include <abnormal-system/abnormal-types.h>   

class BattleContext;

 
 
 
 
 
 
 
 
 
 
 

 
 
 
enum class ApplyAnomalyResult {
    SUCCESS,                
    TARGET_IMMUNE,          
    BLOCKED_BY_EFFECT,      
    TARGET_DEFEATED,        
    INVALID_PARAM,          
    REPLACED_EXISTING,      
    DURATION_EXTENDED,      
    RESISTED_BY_RESISTANCE, 
    REFLECTED,              
    CONVERTED,              
    ROLL_FAILED,            
                            
                            
                            
};

 
 
 
 
 
 
 
 
 
 
 
enum class AnomalyChannel {
    Modern = 0,    
    Ancient = 1,   
    Raw = 2,       
                   
                   
};

 



inline constexpr int random_anomaly_duration() {
    return 0;
}

 









 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
ApplyAnomalyResult apply_anomaly(BattleContext* ctx,
                                 int target,
                                 int anomaly_id,
                                 int duration_rounds = -1,
                                 int actor = -1,
                                 int chance_pct = -1,
                                 ChanceSource source = ChanceSource::Skill);

 













ApplyAnomalyResult apply_anomaly_ancient(BattleContext* ctx,
                                         int target,
                                         int anomaly_id,
                                         int duration_rounds = -1,
                                         int actor = -1,
                                         int chance_pct = -1,
                                         ChanceSource source = ChanceSource::Skill);

 










ApplyAnomalyResult apply_anomaly_raw(BattleContext* ctx,
                                     int target,
                                     int anomaly_id,
                                     int duration_rounds = -1,
                                     int actor = -1,
                                     int chance_pct = -1,
                                     ChanceSource source = ChanceSource::Skill);

 
inline bool try_apply_anomaly(BattleContext* ctx,
                              int target,
                              int anomaly_id,
                              int duration_rounds = -1,
                              int actor = -1) {
    ApplyAnomalyResult r = apply_anomaly(ctx, target, anomaly_id, duration_rounds, actor);
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::CONVERTED;
}

 
 
 

 




struct RandomAnomalyResult {
    int requested = 0;   
    int rolled = 0;      
    int landed = 0;      
};

 



















RandomAnomalyResult attach_random_anomalies(BattleContext* ctx,
                                            int target,
                                            const std::vector<int>& base_pool,
                                            int count,
                                            int probability_pct,
                                            int actor = -1,
                                            ChanceSource source = ChanceSource::Skill);

 









inline std::vector<int> anomaly_pool_control() {
    std::vector<int> pool;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            pool.push_back(id);
        }
    }
    return pool;
}
inline std::vector<int> anomaly_pool_all() {
    std::vector<int> pool;
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        pool.push_back(id);
    }
    return pool;
}

 
 
 

 
























int tick_abnormal_statuses(BattleContext* ctx, int target);

 












int reduce_active_anomaly_rounds(BattleContext* ctx, int target, int delta);

 







int set_anomaly_rounds(BattleContext* ctx, int target, int status_id, int rounds);

 







int dispel_active_anomalies(BattleContext* ctx, int target);

 








int cure_anomalies(BattleContext* ctx, int target, const int* anomaly_ids, int count);

 
 
 
enum class BreakResult {
    SUCCESS,       
    NO_EFFECTS,    
    IMMUNE,        
};

 



BreakResult break_round_effects(BattleContext* ctx, int target);

 
 
 
enum class DamageKind {
    NORMAL,         
    FIXED,          
    PERCENT,        
    PERCENT_VALUE,  
                    
                    
    TRUE_DMG,           
     
     
     
     
     
     
    ATTRIBUTE,
};

 


















void deal_damage(BattleContext* ctx, int target, int amount,
                 DamageKind kind = DamageKind::NORMAL, int actor = -1);
 
 
int land_resolved_attack(BattleContext* ctx, int target, int amount, DamageKind kind, int actor);

 











int consume_shield(BattleContext* ctx, int target, int amount, int* broken_count = nullptr);

 




int pp_restore_slot(BattleContext* ctx, int side, int pet_slot, int skill_slot);
int pp_restore_points(BattleContext* ctx, int target, int slot, int points);


 
 
 

 























 
 
int seal_skill(BattleContext* ctx, int source, int target, int effect_id, bool attribute, bool attack,
               int count, int duration_rounds = 0, bool penetrable = true,
               int source_slot = -1, EffectScope scope = EffectScope::ON_STAGE,
               bool hit_invalid = false, int chance_pct = 100,
               bool consumed_when_pierced = false);

 



















void hit_effect_invalid(BattleContext* ctx, int target, HitInvalidMode mode,
                        int count, bool is_attribute_skill, int source_id = -1);

 
 
 
enum class StatChangeResult {
    SUCCESS,        
    AT_CAP,         
    INVALID_PARAM,  
     
     
    BLOCKED,
};

 
enum class StatDropResult {
    SUCCESS,        
    AT_FLOOR,       
    IMMUNE,         
    INVALID_PARAM,  
};

 


















StatChangeResult stat_change(BattleContext* ctx, int target, int stat, int delta);

 






















StatDropResult stat_drop(BattleContext* ctx, int target, int stat, int amount, int actor = -1);

 

















StatDropResult stat_drop_piercing(BattleContext* ctx, int target, int stat, int amount);

 
 
 
enum class HealResult {
    SUCCESS,        
    INVALID_PARAM,  
};

enum class FixedDamageResult {
    SUCCESS,          
    TARGET_DEFEATED,  
    INVALID_PARAM,    
};

 



HealResult heal(BattleContext* ctx, int target, int fraction_denom);

 



HealResult heal_amount(BattleContext* ctx, int target, int amount);

 













int reset_hp(BattleContext* ctx, int target, int pct);

 






int clear_stat_boosts(BattleContext* ctx, int target);

 




int clear_stat_boosts_as(BattleContext* ctx, int target, int actor);

 









int clear_stat_drops(BattleContext* ctx, int target);

 















bool crit_defense_break(BattleContext* ctx, int defender, int skill_type);

 







int transfer_stat_boosts(BattleContext* ctx, int from, int to);

 




int transfer_stat_boosts_as(BattleContext* ctx, int from, int to, int actor);

 









enum class StatReversalResult {
    REVERSED,    
    NOTHING,     
    BLOCKED,     
};
StatReversalResult stat_reversal(BattleContext* ctx, int target);

 












StatReversalResult stat_boost_reversal(BattleContext* ctx, int target);

 





void grant_guaranteed_first(BattleContext* ctx, int owner, int tier);

 


FixedDamageResult fixed_damage(BattleContext* ctx, int target, int amount);

 






FixedDamageResult deal_pink_damage(BattleContext* ctx, int target, int amount,
                                   DamageKind kind, int actor = -1);
 






FixedDamageResult deal_true_damage(BattleContext* ctx, int target, int amount, int actor);

 


















FixedDamageResult deal_attribute_damage(BattleContext* ctx, int target, int points,
                                        const int element[2], int actor);

 


enum class HpZeroResult {
    EXECUTED,        
    CONVERTED,       
    TARGET_DOWN,     
    INVALID_PARAM,   
};

 





















HpZeroResult force_hp_to_zero(BattleContext* ctx, int target, int actor);
 
HpZeroResult force_hp_to_zero_at(BattleContext* ctx, int target, int slot, int actor);

 
 
 
enum class PpReduceResult {
    SUCCESS,         
    INVALID_PARAM,   
};

 




PpReduceResult pp_reduce(BattleContext* ctx, int target, int amount);

 





PpReduceResult pp_zero_slot(BattleContext* ctx, int target, int slot, int actor = -1);

 







int pp_restore(BattleContext* ctx, int target, int amount, bool only_empty);

enum class RemoveRoundEffectsResult {
    SUCCESS,      
    NONE,         
    IMMUNE,       
    INVALID_PARAM,
};

 



RemoveRoundEffectsResult remove_round_effects(BattleContext* ctx, int target);

enum class DrainHpResult {
    SUCCESS,         
    TARGET_DEFEATED, 
    INVALID_PARAM,
};

 



DrainHpResult drain_hp(BattleContext* ctx, int actor, int target, int fraction_denom);

 



DrainHpResult drain_hp_amount(BattleContext* ctx, int actor, int target, int amount);

 
 
 
 
 
 
 
 
 

 









int count_dead(const BattleContext* ctx, int side, DeadScope scope);

 









int reduce_max_hp_pct(BattleContext* ctx, int side, int slot, int pct, int floor = 1);

 




int raise_max_hp_pct(BattleContext* ctx, int side, int slot, int pct);

 









int reduce_max_hp_flat(BattleContext* ctx, int side, int slot, int amount, int floor = 1);

 




int raise_max_hp_flat(BattleContext* ctx, int side, int slot, int amount);

 

















DefeatResult defeat_pet(BattleContext* ctx, int side, int slot, int actor, DefeatCause cause);

 









int revive_pet(BattleContext* ctx, int side, int slot, int hp);

 


enum class VanishResult {
    VANISHED,           
    ALREADY_VANISHED,   
                        
    INVALID,            
};

 










VanishResult vanish_spirit(BattleContext* ctx, int side, int slot, int actor);

 











int vanish_dead_spirits(BattleContext* ctx, int side, int count, bool include_extra);

 




void register_death_interceptor(BattleContext* ctx, DeathInterceptor interceptor);

 
void remove_death_interceptors(BattleContext* ctx, int source_effect_id);

 








void sync_pending_deaths(BattleContext* ctx);

 
 
 

 


enum class OffFieldTrueDamageResult {
    DEALT,      
    RESIDUE,    
    DEFEATED,   
    PROTECTED,  
    INVALID,    
};

 
















OffFieldTrueDamageResult deal_off_field_true_damage(BattleContext* ctx, int side, int slot,
                                                    int amount, int actor,
                                                    int residue_floor = 0);

 
 
 
 

#endif  
