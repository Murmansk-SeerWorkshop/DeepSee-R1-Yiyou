#ifndef EFFECT_UNIT_H
#define EFFECT_UNIT_H

#include <span>
#include <vector>

#include <effects/effect.h>
#include <primitives/battle_primitives.h>

 
 
 
 
 
 
 
 
 

enum class PrimitiveTag {
    Anomaly,        
    StatChange,     
    Heal,           
    FixedDamage,    
     
    PpReduce,            
    RemoveRoundEffects,  
    DrainHp,             
    Kill,                
    PowerBoost,          
};

 
enum class UnitCondition {
    None,            
    SameElement,     
    FirstMove,       
    SecondMove,      
    TargetNoAnomaly, 
    TargetHasAnomaly,  
    TargetHpBelow,   
};

 
enum class BranchKey {
    Success,        
    Immune,         
    Blocked,        
    TargetDefeated,
    AtCap,          
    Invalid,        
    Never,          
};

struct EffectUnit {
    PrimitiveTag primary_tag = PrimitiveTag::Anomaly;
     
     
    int actor = 0;    
    int target = 1;   
    int param0 = 0;   
    int param1 = 0;   
    int chance_arg = -1;     
    int chance_value = -1;   

     
    UnitCondition condition = UnitCondition::None;
    int condition_param = 0;   

     
    int on_success = -1;
    int on_immune = -1;    
    int on_blocked = -1;
    int on_other = -1;     
};

class ParsedEffectProgram final {
public:
     
     
    explicit ParsedEffectProgram(const std::vector<EffectUnit>& units);

    std::span<const EffectUnit> units() const noexcept { return units_; }
    const EffectUnit* unit_at(int index) const noexcept {
        return index >= 0 && static_cast<std::size_t>(index) < units_.size()
            ? &units_[static_cast<std::size_t>(index)] : nullptr;
    }

private:
    const std::vector<EffectUnit> units_;
};

 
 
 
BranchKey execute_effect_unit(BattleContext* ctx, const EffectArgs& args,
                              const ParsedEffectProgram& program, int root_index);

 
 
 
 
BranchKey execute_effect_unit_unconditional(BattleContext* ctx, const EffectArgs& args,
                                            const ParsedEffectProgram& program, int root_index);

 
 
void execute_parsed_skill_unit(BattleContext* ctx, const EffectArgs& args, bool skip_root_condition);

 
 
 
 
 
typedef bool (*UnitAdmissionFn)(BattleContext*, int owner, int skill_id, int unit_index,
                                int condition);
void add_unit_admission(UnitAdmissionFn fn);
 
bool unit_admission_grants(BattleContext* ctx, int owner, int skill_id, int unit_index,
                           int condition);

#endif  
