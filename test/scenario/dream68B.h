#pragma once
#include "swarm68B.h"
namespace swarm68B {
inline ElfPet dream(int limit,int hp) {
    BattlePetMessage req;
    req.pet_id=3491;
    req.oracle_on=true;
    req.chosen_skills_id={29330,25811,31402,31404,31405};
    req.numerical_base={300,300,300,300,400,limit};
    auto p=PetFactory::create_pet(req);
    p.hp=hp;
    return p;
}
}
