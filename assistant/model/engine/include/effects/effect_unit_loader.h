#ifndef EFFECT_UNIT_LOADER_H
#define EFFECT_UNIT_LOADER_H

#include <string>
#include <vector>

#include <effects/effect_unit.h>

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
int load_effect_unit_from_json(const std::string& unit_json,
                               const std::vector<int>& skill_args,
                               std::vector<EffectUnit>& storage);

#endif  