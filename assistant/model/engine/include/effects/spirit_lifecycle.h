#ifndef SPIRIT_LIFECYCLE_H
#define SPIRIT_LIFECYCLE_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <functional>

class BattleContext;

 
enum class DefeatCause {
    DAMAGE = 0,        
    INSTANT_KILL = 1,  
    HP_CONSUME = 2,    
    EFFECT = 3,        
};

 
 
 
 
 
enum class SwitchCause {
    ACTIVE = 0,     
    DEATH = 1,      
    EXPELLED = 2,   
                    
};

 
enum class DefeatResult {
    DEFEATED = 0,      
    INTERCEPTED = 1,   
    ALREADY_DEAD = 2,  
    NOT_DOWN = 3,      
    INVALID = 4,       
};

 
 
 
 
 
 
 
 
 
enum class DeadScope {
    ROSTER = 0,
    OFF_FIELD = 1,
    NOT_ON_STAGE = 2,
    ALL = 3,
};

 
 
enum class ExtraSpiritState {
    ALIVE = 0,
    DEAD = 1,
    VANISHED = 2,
};

 
 
 
struct ExtraSpirit {
    int element = 0;                
    ExtraSpiritState state = ExtraSpiritState::ALIVE;
    int source_effect_id = 0;       
    int source_side = -1;           
    int linked_slot = -1;           
     
};

 
 
 
struct DeathInterceptor {
    int source_effect_id = 0;     
    int owner = -1;               
    bool sees_hp_consume = false;  
                                   
                                   
    std::function<bool(BattleContext*, int side, int slot, int actor, DefeatCause cause)> fn;
};

#endif  
