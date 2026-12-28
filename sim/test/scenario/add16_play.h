#pragma once
#include "mistike_wuxiang_19.h"
namespace add16 {
using namespace souls19;
inline ElfPet enemy(int speed=600,int hp=60000) {
    return make_pet(2,"对手",{10004,20017,20027,14022,28504},speed,150,hp);
}
inline int pp(Match& m,int side,int i) {return m.front(side).at("skills").at(i).at("pp");}
inline int shield(Match& m,int s=0){return m.front(s).at("shield");}
inline void check(const std::string& label,int want,int got) {
    std::cerr<<"CHECK "<<label<<" expected="<<want<<" actual="<<got<<(want==got?" OK":" FAIL")<<std::endl;
    failures+=want!=got;
}
inline void show(Match& m) {
    for(int s:{0,1}) {
        std::cerr<<"PP"<<s;
        for(auto& sk:m.front(s).at("skills").get<Json::array_t>()) std::cerr<<" "<<sk.at("id")<<"="<<sk.at("pp");
        std::cerr<<" first="<<m.first()<<std::endl;
    }
}
inline void cast(ElfPet host,int slot,int reply=kPass) {
    Match m(host,enemy());
    int before=pp(m,0,slot);
    std::cerr<<"MOVE "<<host.skills[slot].id<<std::endl;
    m.play(slot,reply);
    show(m);
    check("已出招",1,pp(m,0,slot)<before||m.hp(0)==0);
}
}
