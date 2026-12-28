// 参考《术语一览》章节与行号 01:55、10:68。辰坤首发给予盖亚星赎，斯布林蒂替补用彼空·蔚莱唤歌减疗100%。
// 对照无星赎，同血线使用霸威冠宇，受伤后主动强化必须成功，恢复均为零。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    for(int lead:{12,3983}){
        Match d(s,3056,lead,68,0,0,0,4600);
        d.turn(pass);
        int star=d.status(0,38);
        d.turn(pass,swapIn);
        d.turn(pass,37094);
        int hurt=d.hp(0),speed=d.lv(0);
        d.turn(24780);
        check((lead==12?star==0:star>0&&star==d.status(0,38))&&hurt>0&&hurt<d.card(0).at("maxHp")&&d.lv(0)>speed&&d.hp(0)==hurt,
              s,"星赎遇减疗761，首发/星赎始末/受伤/强化后/速度前后",lead,star,d.status(0,38),hurt,d.hp(0),speed,d.lv(0));
    }
});}
