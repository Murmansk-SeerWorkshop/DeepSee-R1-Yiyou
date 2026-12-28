// 实测四次均无空定。seer-fight-lab 3711-shengguang-monika.mjs:512–524。
// 38317 按 736、879、1485、2429 依次判定。仍有提升才进入 1485。
#include "pets_a_actions.h"
using namespace pets_a;
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    for (int prep : {1,0}) {
        Match m(make_pet(3711,"圣光莫妮卡",{38317,38318,29299,26359,38319},500,200,5000),
                make_pet(4,"对手",{20017,20050,10001,10004,20521},300,200,5000));
        m.play(-2,prep);
        if (prep==0) REQUIRE(m.level(1)>0);
        else REQUIRE(m.ctx().has_round_effects(1));
        const auto pp=m.front(1).at("skills");
        m.play(0,-2);
        REQUIRE(m.level(1)==0);
        REQUIRE(!m.status(1,8));
        REQUIRE(!m.status(1,40));
        const auto now=m.front(1).at("skills");
        for(int k=0;k<5;++k) REQUIRE(now[k].at("pp")==pp[k].at("pp"));
    }
}
