// 规则依据：实测按减免量取整。竞技固定伤害同术语七、圣甲·盖亚 M2-1。
// 影翼裁决篇「未被击败」在回合结束后。对照以下两组操作：
// D3-2-1±（先吸取）和 D16-3-0±（沉默扣血或抵抗），不用伤害公式。
// 只按客户端返回的异常区分沉默与抵抗，同一断言覆盖双方位置。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>

using J = nlohmann::json;
using Teams = std::array<fix42::Side, 2>;

const Teams drain{{
    {R"({"party":[{"petId":4355,"skills":[35796,27926,27925,35794,35797],"traitId":2146,"oracle":false,"trustBar":false,"cultivate":{"ev":[0,252,0,0,252,6],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42693,42692,42695],"titleId":471,"resist":{"control":[[7,50],[6,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301099, 1301100, 1301101, 1301102, 1301040}},
    {R"({"party":[{"petId":3516,"skills":[38009,38008,29102,25873,38010],"traitId":2144,"oracle":true,"trustBar":false,"cultivate":{"ev":[252,0,0,6,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42716,42644],"titleId":471,"resist":{"control":[[8,50],[6,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}},
}};

const Teams silence{{
    {R"({"party":[{"petId":3711,"skills":[38318,38317,29299,26359,38319],"traitId":2146,"oracle":true,"trustBar":false,"cultivate":{"ev":[0,252,0,6,0,252],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42693,42692,42695],"titleId":471,"resist":{"control":[[23,50],[6,18]],"uncontrol":[[1,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301035, 1301036, 1301037, 1301038, 1301040}},
    {R"({"party":[{"petId":3056,"skills":[19368,24780,24779,19366,19369],"traitId":2144,"oracle":false,"trustBar":false,"cultivate":{"ev":[252,0,0,6,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42694,42742,42691],"titleId":471,"resist":{"control":[[8,50],[0,18]],"uncontrol":[[5,18]],"damage":[25,25,25],"completeImmunity":5}}}]})", {1301099, 1301100, 1301101, 1301102, 1301040}},
}};

int main() {
    if (!PetFactory::initialize_runtime_data()) return 2;
    bool pass = true;
    for (int side : {0, 1}) {
        for (bool silent : {false, true}) {
            Teams sides = silent ? silence : drain;
            std::array<int, 2> actions = silent ? std::array<int, 2>{26359, 0}
                                                : std::array<int, 2>{27926, 29102};
            if (side != int(silent)) {
                std::swap(sides[0], sides[1]);
                std::swap(actions[0], actions[1]);
            }
            bool seen_hit = false, seen_resist = false;
            for (unsigned seed = 1; seed <= 256; ++seed) {
                LocalBattleControl ctl;
                auto id = fix42::open(ctl, sides, seed);
                fix42::submit(ctl, id, actions);
                const J view = J::parse(ctl.context(id)->getFullStateJson());
                const auto& pet = view.at(side ? "player1" : "player0").at("party").at(0);
                bool resist = false, hit = false;
                for (const auto& status : pet.at("abnormalStates")) {
                    resist |= status.at("id") == 21;
                    hit |= status.at("id") == 30;
                }
                int hp = !silent ? 773 : resist ? 743 : 657;
                int cover = !silent ? 100 : resist ? 100 : 150;
                bool ok = (!silent || hit != resist) && pet.at("hp") == hp && pet.at("cover") == cover;
                if (!ok || (resist ? !seen_resist : !seen_hit))
                    std::cout << (ok ? "OK " : "FAIL ") << (silent ? "D16-3-0" : "D3-2-1")
                              << " side=" << side << " seed=" << seed << " actual=" << pet.at("hp")
                              << "/" << pet.at("cover") << " expected=" << hp << "/" << cover << std::endl;
                pass &= ok;
                seen_hit |= hit;
                seen_resist |= resist;
                if (!silent || (seen_hit && seen_resist)) break;
            }
            if (silent && !(seen_hit && seen_resist)) {
                std::cout << "FAIL 缺沉默或抵抗分支" << std::endl;
                pass = false;
            }
        }
    }
    std::cout << (pass ? "PASS" : "FAIL") << std::endl;
    return pass ? 0 : 1;
}
