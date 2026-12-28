// 参考《术语一览》章节与行号 01:34、07:85、89，官方帝君之赐、帝君之御。主动切入帝君后只抬场下伙伴。
// 圣甲气魄同时有吸血和固定追加，满体帝君免粉，对手的恢复独立。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,12,3056,68,0,0,3550);
    d.turn(pass,24779);
    int hurt=d.hp(0);
    d.turn(swapIn);
    int bench=d.view(0).at("party").at(0).at("hp");
    check(hurt>0&&bench>hurt&&d.card(0).at("id")==3550,s,"帝君入场，场下波克尔体力",hurt,bench);
    int start=d.hp(0);
    d.turn(pass,24779);
    check(d.hp(0)==start,s,"帝君免固定",start,d.hp(0));
    Match a(s,3550,3577);
    start=a.hp(0);
    a.turn(pass,26032);
    check(a.hp(0)==start&&a.lv(1)>0,s,"无始源光命中，帝君免百分比",start,a.hp(0),a.lv(1));
});}
