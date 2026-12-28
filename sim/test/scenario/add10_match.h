#pragma once
#include "mistike_wuxiang_19.h"
namespace add10 {
using namespace souls19;
using Bar=std::array<int,5>;
inline ElfPet fighter(int id,int mark,Bar bar,int speed=500,int hp=60000){
    auto p=make_pet(id,"被测",bar,speed,150,hp,official_mark(id,mark));
    for(auto& s:p.skills)s=Skills(s.id);
    return p;
}
inline int pp(Match& m,int side,int slot){return m.front(side)["skills"][slot]["pp"];}
inline void check(const std::string& label,bool ok){
    std::cerr<<"CHECK "<<label<<(ok?" OK":" FAIL")<<std::endl;
    failures+=!ok;
}
inline void cast(int id,int mark,Bar bar,int i){
    Match m(fighter(id,mark,bar),plain());
    int before=pp(m,0,i);
    std::cerr<<"MOVE "<<bar[i]<<std::endl;
    m.play(i,kPass);
    std::cerr<<"PP "<<before<<" -> "<<pp(m,0,i)<<std::endl;
    // 时点一览 §5.1：自然扣 PP 在行动结束时，晚于本招补 PP，24706 也少 1 点
    check("扣PP "+std::to_string(bar[i]),pp(m,0,i)<before);
}
}
namespace add10 {
struct Enter:Match{
    Enter(bool bench,ElfPet p,ElfPet foe):Match(bench?team(plain(3),p):team(p,plain(3)),team(foe,plain(4))){
        if(bench)play(11,kPass);
    }
};
}
