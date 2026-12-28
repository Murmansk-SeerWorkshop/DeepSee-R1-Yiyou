// 规则依据：实测按减免量取整。竞技固定伤害同术语七、圣甲·盖亚 M2-1。
// 天启帝君 M3-2。低半血时一次吸取 2/3，取整和抗性各算一次。
// 记录每次操作后双方体力。
#include "fix51c_game.h"
int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    {
        Game g(12, {{
            {R"({"party":[{"petId":3550,"skills":[31581,25899,25898,31577,31582],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[7,50],[8,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}},
            {R"({"party":[{"petId":4808,"skills":[38054,29128,29127,38053,38055],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[0,50],[6,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}}
        }});
        g.turn(25899, 38054);
        check("Low38054-1 双方体力", {g.front(0).at("hp"), g.front(1).at("hp")}, {925, 771});
    }
    {
        Game g(12, {{
            {R"({"party":[{"petId":3550,"skills":[31581,25899,25898,31577,31582],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42644,42716],"titleId":471,"resist":{"control":[[8,50],[6,18]],"uncontrol":[[2,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301099, 1301100, 1301101, 1301102, 1301040}},
            {R"({"party":[{"petId":3577,"skills":[31846,26032,26031,31844,31847],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,0,252,6],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42742,42694,42691],"titleId":471,"resist":{"control":[[23,50],[8,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}}
        }});
        g.turn(25899, 31847);
        check("Low31847-4 双方体力", {g.front(0).at("hp"), g.front(1).at("hp")}, {961, 506});
    }
    std::cout << "failures=" << failures << std::endl;
    return failures != 0;
}
