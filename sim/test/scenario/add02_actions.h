#pragma once
#include "pets_a_actions.h"
namespace add02 {
using namespace pets_a;
constexpr int pass = -2;
inline ElfPet pet(int id, std::array<int, 5> bar, int speed = 500, int hp = 1000) {
    BattlePetMessage b;
    b.pet_id = id;
    b.chosen_skills_id = bar;
    b.oracle_on = true;
    b.numerical_base = {300, 300, 300, 300, speed, hp};
    return PetFactory::create_pet(b);
}
inline ElfPet foe(int speed = 180, int hp = 3000) {
    return make_pet(2, "普通", {10004, 20017, 14022, 20027, 28809}, speed, 100, hp);
}
inline Team entry(ElfPet host, bool bench) {
    auto a = lineup(host);
    if (bench) std::swap(a[0], a[1]);
    return a;
}
inline int pp(Match &m, int side, int slot) { return m.front(side)["skills"][slot]["pp"]; }
inline void use(int id, std::array<int, 5> bar, int slot, int full) {
    for (int b : {pass, 0}) {
        Match m(pet(id, bar), foe(b == pass ? 180 : 900));
        auto skill = bar[slot];
        std::cerr << "MOVE " << skill << " pp=" << pp(m, 0, slot) << std::endl;
        REQUIRE(pp(m, 0, slot) == full);
        m.play(slot, b);
        int left = pp(m, 0, slot);
        std::cerr << "USED " << skill << " pp=" << left << std::endl;
        if (id == 4808)
            REQUIRE(left == full); // 低于对方，回合后补PP
        else
            REQUIRE(left == full - 1);
    }
}
} // namespace add02
