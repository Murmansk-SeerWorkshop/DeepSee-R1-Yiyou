#ifndef ELEMENTAL_ATTRIBUTES_H
#define ELEMENTAL_ATTRIBUTES_H

#include <iostream>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

 

 
class ElementalAttributes {
public:
     
    ElementalAttributes();
    ~ElementalAttributes();
    void loadElementalAttributes();

     
     
     
    static std::unordered_map<int, std::pair<int, int> > typeComponents;

     
     
     
     
     
    static std::pair<int, int> componentsOf(int type_id);

     
    static double restraintCell(int attacker_id, int defender_id);

 
    static std::vector<std::pair<std::string, int> > elementalAttributes;
     
     
    static std::vector<std::vector<double> > elementalAttributesRestraints;
};

#endif  