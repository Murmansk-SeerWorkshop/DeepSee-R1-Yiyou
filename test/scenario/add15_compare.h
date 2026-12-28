#pragma once
#include "add15_match.h"
namespace add15 {
// 只给对照组去掉一个登记。所有断言只看双方正式行动后的面板。
inline ElfPet without(ElfPet p,int id,int slot=0){
    auto& skill=p.skills[slot];
    auto remove=[id](const SkillEffectNode& n){return n.effect.id==id;};
    for(auto& [result,nodes]:skill.effectBranches)std::erase_if(nodes,remove);
    std::erase_if(skill.selection_effects_,remove);
    std::cerr<<"CONTROL without "<<id<<" move "<<skill.id<<std::endl;
    return p;
}
}
