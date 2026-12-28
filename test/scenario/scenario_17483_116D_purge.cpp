// 词条08:53-55，时点一览§7⑥，官方765持续三轮。以已经存在的正等级区别即时撤回和扣减点消强。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,3033,12);
    d.turn(pass,20017);
    check(d.lv(1)==2,s,"高速移动",d.lv(1));
    d.turn(24736);
    check(d.lv(1)==0,s,"渡世渡劫当回合清已有强化",d.lv(1));
    for(int t=2;t<=4;++t){
        d.turn(pass,20017);
        check(d.lv(1)==(t<=3?0:2),s,"三轮内消强，期满再提速",t,d.lv(1));
    }
});}
