#pragma once
#include "pets_a_actions.h"
using namespace pets_a;
constexpr int pass = -2;
inline ElfPet host(int id, int mark, int skill, int speed = 500, int atk = 150, int hp = 6000) {
    return make_pet(id, "受测", {skill, 20017, 10004, 14022, 20027}, speed, atk, hp,
                    official_mark(id, mark));
}
inline ElfPet foe(int speed = 200, int atk = 150) {
    return make_pet(2, "对照", {10004, 20017, 14022, 35285, 20027}, speed, atk, 6000);
}
inline int pp(Match &m, int side, int slot = 0) {
    return m.front(side)["skills"][slot]["pp"].get<int>();
}
inline void check(int id, bool slow, std::string name, int want, int got) {
    std::cerr << "CASE " << name << "\n";
    result(id, slow, std::to_string(want), std::to_string(got));
}
inline void exercise(int id, int mark, std::initializer_list<int> moves) {
    for (int move : moves)
        for (bool slow : {false, true}) {
            Match m(host(id, mark, move, slow ? 100 : 500), foe());
            int before = pp(m, 0);
            std::cerr << "MOVE " << move << " slow=" << slow << "\n";
            m.play(0, 1);
            std::cerr << "PP " << before << " -> " << pp(m, 0) << "\n";
            check(move, slow, "敌方存活时完成回合", 1, m.hp(1) > 0);
        }
}
inline Match enter(int id, int mark, int skill, bool bench) {
    auto t = lineup(host(id, mark, skill));
    if (bench)
        std::swap(t[0], t[1]);
    return Match(t, lineup(foe()));
}
