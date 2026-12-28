// 影翼17、24-27，晨曦16、27-28，术语07:150。35%抗晨曦满血零红固定130。
// 第一击先损血才观察受击回血，避免满血截断。装备数值直接对照同培养无装备阵容。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match plain(s,12,12,68,0,0,3056),wing(s,12,12,68,462,0,3056),dawn(s,12,12,68,447,0,3056);
    for(int i:{0,1}){
        auto base=plain.full(0).at("baseStats"),w=wing.full(0).at("baseStats"),d=dawn.full(0).at("baseStats");
        auto diff=[&](J& u,const char* k){return u.at(k).get<int>()-base.at(k).get<int>();};
        check(diff(w,"attack")==60&&diff(w,"specialAttack")==60&&diff(w,"speed")==80,s,"裁决双攻速度",i,base,w);
        check(diff(d,"speed")==60&&diff(d,"hp")==60,s,"晨曦速体",i,base,d);
        if(i==0){plain.turn(swapIn);wing.turn(swapIn);dawn.turn(swapIn);}
    }
    Match z(s,12,12,68,447);
    int before=z.hp(1);
    z.turn(20017);
    check(z.hp(1)==before,s,"属性无追粉",before,z.hp(1));
    z.turn(10036);
    check(before-z.hp(1)==130,s,"零红晨曦追130",before,z.hp(1));
    Match m(s,12,12,68,447,447);
    before=m.hp(1);
    m.turn(10036);int after=m.hp(1);
    m.turn(10036);
    check(before-after==130&&after-m.hp(1)==30,s,"晨曦镜像零红，次击净减30",before,after,m.hp(1));
    Match h(s,12,4532,68,462);
    h.turn(pass,28383);
    check(h.full(0).at("cover")==0,s,"首回合满体不授罩",h.hp(0),h.full(0).at("cover"));
    h.turn(300656);
    check(h.full(0).at("cover")==0,s,"次回合损血不补罩",h.hp(0),h.full(0).at("cover"));
});}
