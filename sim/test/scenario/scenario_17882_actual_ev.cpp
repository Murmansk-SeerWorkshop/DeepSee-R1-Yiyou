// 4865 的物防裸值。只给性格和学习力，不叠加道具与账号加成。
// 学习力 102 除不尽 4：先乘性格再取整得 314，提前截断会得 313。
#include <entities/pet_factory.h>
#include <server/battle_init.h>
#include <iostream>
#include "../../src/server/battle_init.cpp"
int main(){
    if (!PetFactory::initialize_runtime_data())return 2;
    std::array<BattlePetMessage,6> party;
    std::string err;
    const std::string msg=R"({"party":[{"petId":4865,"skills":[38244,29251,29252,38245,38246],"cultivate":{"ev":[0,0,102,0,252,0],"natureId":4,"hpCap20":false,"guild":false,"annual":false}}]})";
    if(!server::decode_party_json(msg,party,err)){std::cerr<<err;return 2;}
    auto pet=PetFactory::create_pet(party[0]);
    int def=pet.numericalBase[static_cast<NumericalPropertyIndex>(2)];
    std::cout<<"4865 EV102 物防 "<<def<<" 期望314"<<std::endl;
    return def==314?0:1;
}
