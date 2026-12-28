// 参考《术语一览》章节与行号 07:9-11，灵巢篇81、173和冰魄篇S1-1。轮回打单冰0.5倍，200属伤应减60，
// 战斗阶段末双方各受60真伤。只看正常选招后的两张体力面板。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,4599,3886);
    int a=d.hp(0),b=d.hp(1);
    d.turn(28584);
    check(a-d.hp(0)==60&&b-d.hp(1)==100,s,"魂殒若梦→觉醒冰王，灵巢及冰王前后体力",a,d.hp(0),b,d.hp(1));
});}
