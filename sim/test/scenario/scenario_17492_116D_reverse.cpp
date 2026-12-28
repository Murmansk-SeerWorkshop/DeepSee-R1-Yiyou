// 参考《术语一览》章节与行号 08:64-67、89-93。无始源光还会自动增加攻速，以两场同动作的空过和反强逐槽对照。
// 849只检查免弱方没有下降。吸取方是否获得提升等录像裁定。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match lock(s,4329,3033);
    lock.turn(pass,24736);
    auto raised=lock.card(1).at("levels");
    lock.turn(35660);
    check(raised==J::array({2,2,2,2,2,2})&&lock.card(1).at("levels")==J::array({-2,-2,-2,-2,-2,-2}),
         s,"静夜沉沉反转六项",raised,lock.card(1).at("levels"));
    Match no(s,4329,3577),plain(s,4329,3577);
    for(auto* m:{&no,&plain})m->turn(pass,26032);
    plain.turn(pass);no.turn(35660);
    const auto control=plain.card(1).at("levels");
    check(no.lv(1)>0&&control==no.card(1).at("levels"),s,"免弱光螳螂阻止反强",control,no.card(1).at("levels"));
    Match steal(s,3425,3577);
    steal.turn(25635);
    check(steal.card(1).at("levels")==J::array({0,0,0,0,0,0}),s,"御灵圣光对免弱，记录双方",steal.card(0).at("levels"),steal.card(1).at("levels"));
});}
