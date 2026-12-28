#ifndef ENTITIES_EFFECT_PARAM_H
#define ENTITIES_EFFECT_PARAM_H

#include <cstdint>
#include <vector>

 
 
 
 
 
 
 
 
 
 
 
struct EffectParamOverride {
    int skill_id = 0;    
    int effect_id = 0;   
    int arg_index = 0;   
    int value = 0;       
};

 
 
 
 
 
 
 
 
 
 
struct DisabledEffects {
     
    std::vector<int> skill_effects;
     
    std::vector<int> soul_marks;
    bool empty() const { return skill_effects.empty() && soul_marks.empty(); }
};

#endif   
