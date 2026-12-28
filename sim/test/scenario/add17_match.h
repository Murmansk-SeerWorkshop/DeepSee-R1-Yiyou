#pragma once
#include "pets_a_actions.h"
namespace add17 {
using namespace pets_a;
constexpr int pass = -2;
inline ElfPet rival() {
    return make_pet(2, "普通", {10004, 20017, 14022, 20027, 28884}, 180, 180, 6000);
}
inline int pp(Match &m, int s, int i) { return m.front(s).at("skills").at(i).at("pp"); }
inline void expect(int id, bool condition, const char *what) {
    std::cerr << what << " ";
    result(id, false, "1", condition ? "1" : "0");
}
inline void cast(Match &m, int i, int other = pass) {
    int before = pp(m, 0, i);
    m.play(i, other);
    std::cerr << "slot " << i << " PP " << before << " -> " << pp(m, 0, i) << "\n";
    expect(11700, pp(m, 0, i) == before - 1, "PP -1");
}
} // namespace add17
