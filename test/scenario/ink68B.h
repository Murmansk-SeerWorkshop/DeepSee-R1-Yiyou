#pragma once
#include "swarm68B.h"
namespace swarm68B {
inline ElfPet ink() {
    BattlePetMessage req;
    req.pet_id=3932;
    req.oracle_on=true;
    req.chosen_skills_id={29093,33652,26900,33648,33653};
    req.numerical_base={300,300,300,300,300,1000};
    return PetFactory::create_pet(req);
}
}
