// 参考《术语一览》章节与行号 01:120-124、07:139-142、官方69。药剂扣药品标称量，至多扣到1；PP药不扣血。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,4532,12);
    d.turn(28383,20017);
    int h=d.hp(1);
    d.turn(pass,300018);
    check(d.hp(1)==h,s,"孑刃沥血后用活力药",h,d.hp(1));
    bool edge=false;
    for(int i=0;i<4&&!d.ended();++i){
        int before=d.hp(1);
        d.turn(pass,300656);
        if(before>250)check(before-d.hp(1)==250,s,"王牌体力药剂应扣250",before,d.hp(1));
        else{
            check(d.hp(1)==1&&!d.ended(),s,"反噬留1，仍可选招",before,d.hp(1));
            edge=true;
            if(!d.ended()){int old=d.lv(1);d.turn(pass,20017);check(d.lv(1)>old,s,"存活后高速移动",old,d.lv(1));}
            break;
        }
    }
    check(edge,s,"进入反噬下限");
});}
