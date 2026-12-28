// 实测四次均无空定。seer-fight-lab 3711-shengguang-monika.mjs:512–524。
// 圣光莫妮卡 M4-3/4：消强后无提升不尝试异常。下方的护强组保留睡眠失败补空定。
#include "pets_a_actions.h"
using namespace pets_a;
int main() {
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int prep : {-2,1,2}) {
        Match m(make_pet(3711,"圣光莫妮卡",{38317,38318,29299,26359,38319},500,200,5000),
                make_pet(4600,"斯布林蒂",{20017,28586,20500,37093,37094},300,200,12000));
        m.play(-2,0);
        m.play(-2,prep);
        REQUIRE(m.level(1)>0);
        const auto before=m.front(1).at("skills");
        m.play(0,-2);
        REQUIRE(m.level(1)==0);
        result(1485,prep==1,"无",
            m.status(1,8)?"睡眠":m.status(1,40)?"空定":"无");
        if(prep==2) {
            auto skills=m.front(1).at("skills");
            // 879 已断圣光气，五槽各自保留使用后的 PP。
            for(int i=0;i<5;++i) result(2429,false,before[i].at("pp").dump(),skills[i].at("pp").dump());
        }
    }
    // 先用固化力场(1683)护强，让736无法清掉高速移动。879随后断掉护强，
    // 强化本身仍在。1485须走睡眠，若大数回廊仅免一次，仍有空定补偿（319）。
    for(bool immune : {false,true}) {
        Match m(make_pet(3711,"圣光莫妮卡",{38317,38318,29299,26359,38319},500,200,5000),
                make_pet(4600,"斯布林蒂",{20017,28586,20500,28755,37094},300,200,12000));
        m.play(-2,0);
        m.play(-2,3);
        m.play(-2,immune ? 1 : -2);
        REQUIRE(m.level(1)>0);
        m.play(0,-2);
        REQUIRE(m.level(1)>0);
        result(1485,immune,immune?"空定":"睡眠",
               m.status(1,8)?"睡眠":m.status(1,40)?"空定":"无");
    }
    REQUIRE(failures==0);
}
