// 规则依据：实测按减免量取整。竞技固定伤害同术语七、圣甲·盖亚 M2-1。
// 1647 低半血，见用例 LowZ31847-2。
#include "fix51c_game.h"
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    Game g(12, {{
        {R"({"party":[{"petId":4762,"skills":[37913,29048,29047,37912,37914],"traitId":2146,"oracle":false,"trustBar":false,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[6,50],[9,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}},
        {R"({"party":[{"petId":3577,"skills":[31846,26032,26031,31844,31847],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42742,42694,42691],"titleId":471,"resist":{"control":[[7,50],[8,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}}
    }});
    g.turn(29048, 31847);
    check("LowZ31847-2 双方体力", {g.front(0).at("hp"), g.front(1).at("hp")}, {865, 506});
    std::cout << "failures=" << failures << std::endl;
    return failures != 0;
}
