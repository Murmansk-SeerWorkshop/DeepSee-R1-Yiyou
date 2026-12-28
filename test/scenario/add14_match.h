#pragma once
#include "mistike_wuxiang_19.h"
namespace add14 {
using namespace souls19;
inline int pp(Match &m, int side, int slot) { return m.front(side).at("skills").at(slot).at("pp"); }
inline int empty(Match &m, int side) {
    int n = 0;
    for (auto &s : m.front(side).at("skills").get<Json::array_t>())
        n += s.at("pp") == 0;
    return n;
}
struct Pool {
    int id, mark;
    std::vector<int> ids;
    ElfPet pet(int speed = 150, int alt = 0) const {
        return make_pet(id, std::to_string(id), {ids[0], ids[1], ids[2], ids[3], ids.back()}, speed, 180,
                        6000, official_mark(id, alt ? alt : mark));
    }
    void exercise() const {
        for (int move : ids)
            for (bool late : {false, true}) {
                auto a = pet(late ? 100 : 500);
                int slot = move == ids.back() ? 4 : 0;
                a.skills[slot] = Skills(move);
                if (!late)
                    a.hp = 2400;
                auto b = make_pet(2, "对手", {10004, 20017, 14022, 20027, 10630}, 200, 180, 12000);
                Match m(a, b);
                m.play(kPass, 1);
                std::cerr << "MOVE " << move << " late=" << late << std::endl;
                m.play(slot, 0);
                for (int side : {0, 1}) {
                    auto panel = m.front(side);
                    std::cerr << "PANEL " << side << " hp=" << panel.at("hp") << " lv=" << panel.at("levels")
                              << " pp=";
                    for (auto &s : panel.at("skills"))
                        std::cerr << s.at("pp") << ",";
                    std::cerr << " state=" << panel.at("abnormalStates") << std::endl;
                }
            }
    }
};
} // namespace add14
