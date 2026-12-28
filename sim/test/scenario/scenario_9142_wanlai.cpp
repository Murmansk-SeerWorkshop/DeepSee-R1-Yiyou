// 实测四次均无空定。seer-fight-lab 3711-shengguang-monika.mjs:512–524。
// 圣光莫妮卡 M4-1 至 M4-4：736 清强、879 断回合，再分别判 1485、2429。
#include "pets_a_actions.h"
using namespace pets_a;
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    for (int prep : {0,1,-2}) {
        Match b(make_pet(3711,"圣光莫妮卡",{38317,38318,29299,26359,38319},400,200,5000),
                make_pet(4,"对手",{20017,20050,10001,10004,20521},300,200,5000));
        b.play(-2,prep);
        if (prep==0) REQUIRE(b.level(1)>0);
        const auto before=b.front(1).at("skills");
        b.play(0,-2);
        const auto skills=b.front(1).at("skills");
        std::string pp;
        for (auto &s:skills) pp+=s.at("pp")==0?'0':'+';
        result(2429,false,"+++++",pp);
        for (int i=0;i<5;++i) REQUIRE(skills[i].at("pp")==before[i].at("pp"));
        const bool fixation=b.status(1,40);
        result(1485,false,"无空定",fixation?"空定":"无空定");
        CHECK(b.level(1)==0,"同招仍清速度强化");
    }
    // 电灵祝福 821 护住用技回血。879 断不掉时，2429 仍须将五槽全部清零。
    Match guarded(make_pet(3711,"圣光莫妮卡",{38317,38318,29299,26359,38319},400,200,5000),
                  make_pet(4,"对手",{25582,20050,10001,10004,20521},300,200,5000));
    guarded.play(-2,0);
    REQUIRE(guarded.level(1)>0);
    auto bar=guarded.front(1).at("skills");
    for(const auto& skill:bar) REQUIRE(skill.at("pp")>0);
    guarded.play(0,-2);
    bar=guarded.front(1).at("skills");
    for(const auto& skill:bar) REQUIRE(skill.at("pp")==0);
    REQUIRE(failures==0);
}
