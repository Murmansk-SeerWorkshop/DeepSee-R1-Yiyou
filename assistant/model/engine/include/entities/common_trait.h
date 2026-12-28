#ifndef COMMON_TRAIT_H
#define COMMON_TRAIT_H

#include <string>
#include <vector>

 
 
 
struct CommonTrait {
    int id = 0;                
    int effect_id = 0;         
    std::string name;          
    int star_level = 0;        
    std::string description;   
    std::vector<int> args;     
};

#endif  
