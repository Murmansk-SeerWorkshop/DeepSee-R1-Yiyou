#pragma once
#include "pets_a_actions.h"

namespace swarm68B {
using namespace pets_a;
constexpr int pass = -2;

inline ElfPet pet(int id, std::array<int, 5> skills, int hp, int speed) {
    BattlePetMessage req;
    req.pet_id = id;
    req.chosen_skills_id = skills;
    req.numerical_base = {300,300,300,300,speed,hp};
    return PetFactory::create_pet(req);
}
inline ElfPet dilu(int hp = 1121) {
    return pet(4903, {38392,29352,29351,38391,38393}, hp, 400);
}
inline ElfPet dragon() {
    return pet(4712, {28936,28935,28934,28933,28937}, 1060, 350);
}
inline ElfPet king() {
    return pet(3022, {24717,24707,19248,19227,19230}, 1150, 360);
}
inline Team side(ElfPet lead, ElfPet sub) {
    auto team = make_party(PetFactory::create_empty_pet());
    team[0] = std::move(lead);
    team[1] = std::move(sub);
    return team;
}
inline void observe(bool reversed, const char* label, int want, int got) {
    std::cerr << label << " ";
    result(4903, reversed, std::to_string(want), std::to_string(got));
}
inline int fifth(Match& m, int side) {
    return m.front(side).at("skills").at(4).at("pp");
}
}
