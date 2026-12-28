// 参考《术语一览》章节与行号 08:92、103。静夜沉沉反转并锁弱，反馈落地重置不属于解除或反转。
#include "duel_116D.h"
using namespace check116d;
int main(){return run([](int s){
    Match d(s,4329,3954);
    d.turn(pass,28341);
    auto positive=d.card(1).at("levels");
    d.turn(35660);
    auto neg=d.card(1).at("levels");
    d.turn(pass,26949);
    check(positive==J::array({1,1,1,1,1,1})&&neg==J::array({-1,-1,-1,-1,-1,-1})&&
          d.card(0).at("levels")==J::array({-2,-2,-2,-2,-2,-2})&&d.card(1).at("levels")==J::array({0,0,0,0,0,0}),
          s,"反强锁弱后反馈",positive,neg,d.card(0).at("levels"),d.card(1).at("levels"));
});}
