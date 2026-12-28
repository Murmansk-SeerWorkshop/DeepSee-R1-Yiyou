#pragma once
// 9210–9216 共用。双方每一步都走 submit_operation，结果只读客户端面板与先手。
#include "pets_a_actions.h"
namespace souls19 {
using namespace pets_a;
constexpr int kHit = 10004, kUp = 20017, kLock = 28809, kBurn = 37526, kScorch = 22;
constexpr int kPass = -2;
inline ElfPet sure(ElfPet p) {
    for (auto& s : p.skills) { s.must_hit = 1; s.accuracy = 100; }
    return p;
}
// 14022 破防重击：100% 令对手防御-1。
constexpr int kDrop = 14022;
// 技能：0 拍打、1 高速移动、2 魂劫骇咒（+1 锁）、3 月下伏（PP 总和更高则焚烬）。
inline ElfPet misti(int hp = 60000, int speed = 500) {
    return sure(make_pet(4676, "米斯蒂克", {kHit, kUp, kLock, kBurn, kHit}, speed, 150, hp,
                         official_mark(4676, 2268)));
}
inline ElfPet plain(int id = 2, int speed = 200, int atk = 150, int hp = 60000) {
    return sure(make_pet(id, "普通", {kHit, kUp, kLock, kBurn, kDrop}, speed, atk, hp));
}
inline Team team(ElfPet lead, ElfPet bench) {
    Team t = make_party(bench);
    t[0] = std::move(lead);
    return t;
}
// 月下伏的条件是 PP 总和高于对手：把使用者的 PP 补足，其余照正式动作走。
inline void full_pp(Match& m, int side) {
    for (auto& s : m.ctx().getPet(side).skills) s.pp = 99;
}
inline int level_sum(Match& m, int side) {
    int n = 0;
    for (int i = 0; i < 6; ++i) n += m.level(side, i);
    return n;
}
inline void eq(int id, bool second, const std::string& what, int want, int got) {
    std::cerr << "CASE " << what << std::endl;
    result(id, second, std::to_string(want), std::to_string(got));
}
// 对手这一下高速移动是否生效（速度 +2；她在场时 ② 可能同时 -1，所以只看有没有升）。
inline bool speed_up_works(Match& m, int mine) {
    const int before = m.level(1);
    m.play(mine, 1);
    return m.level(1) > before;
}
// 米斯蒂克开局给对手挂 3 层锁：对手空过（回合末 +2），她用魂劫骇咒（+1）。
inline void three_locks(Match& m) { m.play(2, kPass); }
inline int finish() { REQUIRE(failures == 0); return 0; }
}
