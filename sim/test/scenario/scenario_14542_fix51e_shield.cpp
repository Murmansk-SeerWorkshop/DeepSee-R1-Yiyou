// 玄武 M1-3，实测的 139 红只发 300 盾。实测的 2595 均为 300→300。
// 同一次在场连续施放、换不带 1120 的攻击、换下再上场。只读玩家护盾栏。
#include "pets_a_actions.h"
using namespace pets_a;
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    auto x = make_pet(4995, "镇世神岳·玄武", {38549,29464,29463,38548,38550},
                      500,60,30000,official_mark(4995,2553));
    auto rival = make_pet(4644,"克雷弗德",{37357,28726,28725,37354,37358},
                          200,150,30000,official_mark(4644,2231));
    Match m(x,rival);
    auto shield = [&](int n) { result(1120,false,std::to_string(n),m.front(0).at("shield").dump()); };
    m.play(3,-2); shield(300);
    m.play(3,-2); shield(300);
    m.play(4,-2); shield(300);
    m.play(11,-2);
    m.play(10,-2); shield(0);
    REQUIRE(failures==0);
}
