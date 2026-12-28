#pragma once
#include "mistike_wuxiang_19.h"
namespace add09 {
using namespace souls19;
inline int pp(Match& m,int s,int i=0){return m.front(s).at("skills").at(i).at("pp");}
inline void check(bool b,const char* label){
    std::cerr<<label<<" "<<(b?"OK":"FAIL")<<std::endl;
    failures+=!b;
}
inline ElfPet host(int p,int mark,int move,int speed=300){
    auto pet=make_pet(p,"参战",{move,20017,10004,20027,14022},speed,100,3000,official_mark(p,mark));
    if(p==4186) pet.elementalAttributes={15,0};
    return pet;
}
inline void play_pool(int p,int mark,std::initializer_list<int> ids){
    for(int move:ids){
        for(bool second:{false,true}){
            auto a=host(p,mark,move,second?100:500);
            auto b=plain(2,200,100,12000);
            if(second) a.hp=1200;
            Match m(a,b);
            std::cerr<<"MOVE "<<move<<" wounded="<<second<<std::endl;
            int before=pp(m,0);
            m.play(0,second?1:kPass);
            std::cerr<<"PP "<<before<<" -> "<<pp(m,0)<<std::endl;
            check(pp(m,0)<=before,"PP within initial stock");
        }
    }
}
}
