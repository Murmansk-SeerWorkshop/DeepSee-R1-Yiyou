// 天堂极龙兽的战阶末恢复同受减疗限制，减疗100%期间既不回体也不增加临时上限。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,4921,3983,68,0,0,0,4600);
    d.turn(pass);
    d.turn(pass,swapIn);
    d.turn(pass,37094);
    int hurt=d.hp(0),cap=d.card(0).at("maxHp");
    d.turn(pass);
    check(d.status(0,38)>0&&hurt>0&&d.hp(0)==hurt&&cap==d.card(0).at("maxHp"),
          s,"星赎遇761龙兽体力与上限",d.status(0,38),hurt,d.hp(0),cap,d.card(0).at("maxHp"));
});}
