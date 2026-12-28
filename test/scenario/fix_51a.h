#pragma once
#include "fix42_lab.h"
#include <nlohmann/json.hpp>

// 阵容和操作走对局入口。固定公开随机种子，每一轮只读客户端双方体力。
namespace fix51a {
template<std::size_t N>
int run(const std::array<unsigned, N>& seeds, const fix42::Case (&cases)[N]) {
    if (!PetFactory::initialize_runtime_data()) return 2;
    bool pass = true;
    for (std::size_t k = 0; k < N; ++k) {
        const auto& c = cases[k];
        LocalBattleControl control;
        const auto battle = fix42::open(control, c.sides, seeds[k]);
        int round = 0;
        for (const auto& t : c.turns) {
            fix42::submit(control, battle, t.move);
            ++round;
            const nlohmann::json view = nlohmann::json::parse(control.context(battle)->getFullStateJson());
            for (int i : {0, 1}) {
                const auto& side = view.at(i ? "player1" : "player0");
                const int hp = side.at("party").at(side.at("onStage").get<int>()).at("hp");
                const bool same = hp == t.want_hp[i];
                std::cout << (same ? "OK " : "FAIL ") << c.name << " R" << round
                          << " P" << i << " HP=" << hp << " want=" << t.want_hp[i] << '\n';
                pass &= same;
            }
        }
    }
    return pass ? 0 : 1;
}
} // namespace fix51a
