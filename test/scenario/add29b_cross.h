#pragma once
#include "add05_match.h"
namespace cross29 {
using namespace add05;
// 同一对角色交换座位与速度。先后手一律读回合战报。
struct Cross : Match{
    int s,t;
    Cross(int side,Team a,Team b,int seed=807313):Match(side?b:a,side?a:b,seed),s(side),t(1-side){}
    Cross(int side,ElfPet a,ElfPet b,int seed=807313):Cross(side,lineup(a),lineup(b),seed){}
    void go(int x,int y){
        play(s?y:x,s?x:y);
        std::cerr<<"CROSS left="<<s<<" first="<<first()<<" covers="<<front(s)["cover"]<<"/"<<front(t)["cover"]<<std::endl;
    }
    void order(bool fast){check("双方出手顺序",first()==(fast?s:t));}
};
inline ElfPet actor(int id,int soul,std::array<int,5> moves,int speed,int hp=30000,int atk=100){
    return sure(make_pet(id,"同场",moves,speed,atk,hp,official_mark(id,soul)));
}
}
