// 辰坤先在场一整轮再换猩猩，对照无星赎。盖亚属性只在受伤后使用。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    for(int lead:{12,3983}){
        Match d(s,3056,lead,68,0,0,0,4649);
        d.turn(pass);
        int star=d.status(0,38);
        d.turn(pass,swapIn);
        d.turn(pass,37388);
        int hurt=d.hp(0),speed=d.lv(0);
        d.turn(24780);
        check((lead==12?star==0:star>0&&star==d.status(0,38))&&hurt>0&&hurt<d.card(0).at("maxHp")&&d.lv(0)>speed&&d.hp(0)==hurt,
              s,"星赎×星火，首发/状态始末/受伤/属性后/速度前后",lead,star,d.status(0,38),hurt,d.hp(0),speed,d.lv(0));
    }
});}
