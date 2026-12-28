#pragma once
#include "mistike_wuxiang_19.h"
namespace b66 {
using namespace souls19;
inline ElfPet actor(int p, int speed=450,int hp=12000) {
    switch (p) {
    case 4599:return make_pet(p,"灵巢之主·索杰德尔",{37083,28583,28584,37087,37088},speed,160,hp,official_mark(p,2193));
    case 4971:return make_pet(p,"黄月英",{38662,29528,29529,38663,38664},speed,160,hp,official_mark(p,2577));
    case 4421:return make_pet(p,"赤胆游龙·赵云",{36127,36130,28088,36131,36132},speed,160,hp,official_mark(p,2020));
    case 3940:return make_pet(p,"鬼神无双·吕布",{33691,29135,26920,33693,33694},speed,160,hp,official_mark(p,1578));
    default:throw std::invalid_argument("unknown team member");
    }
}
inline ElfPet target(int speed=200,int hp=12000){
    return sure(make_pet(2,"控制与强化",{10359,20017,14022,20231,20027},speed,120,hp));
}
inline int pp(Match& m,int side,int slot){return m.front(side).at("skills").at(slot).at("pp");}
inline void check(std::string what,int got,int want){
    std::cerr<<"CHECK "<<what<<" expected="<<want<<" actual="<<got<<(want==got?" OK":" FAIL")<<std::endl;
    failures+=want!=got;
}
inline Team startWith(ElfPet p,bool bench){return bench?team(target(),p):team(p,target());}
}
