#pragma once
#include "pets_a_actions.h"
// 按 builds-121 的原栏和神谕开关，经正式 PetFactory 建队。仅设对照面板及开局伤势。
namespace e68 {
using namespace pets_a;
constexpr int pass=-2;
inline ElfPet unit(int id,int defense=350,int attack=320){
    BattlePetMessage q;
    q.pet_id=id;
    switch(id){
    case 3432: q.chosen_skills_id={38552,38551,29465,25652,38553}; q.oracle_on=true; break;
    case 3541: q.chosen_skills_id={29016,31663,25940,31661,38372}; q.oracle_on=true; break;
    case 3637: q.chosen_skills_id={32177,26195,26194,32175,32178}; break;
    case 4444: q.chosen_skills_id={38383,29346,29345,38382,38384}; break;
    case 4147: q.chosen_skills_id={37963,34698,27396,27395,38437}; q.oracle_on=true; break;
    case 3983: q.chosen_skills_id={29193,33902,27025,33898,37964}; q.oracle_on=true; break;
    case 3986: q.chosen_skills_id={33893,27021,27020,33889,33894}; break;
    case 4219: q.chosen_skills_id={37620,35071,27579,27578,38042}; q.oracle_on=true; break;
    case 4354: q.chosen_skills_id={38118,27924,27923,35788,38348}; q.oracle_on=true; break;
    case 4510: q.chosen_skills_id={36614,36613,28317,28316,28318}; break;
    case 4574: q.chosen_skills_id={36953,28505,28504,36950,36954}; break;
    case 4622: q.chosen_skills_id={37221,28660,28659,37218,37222}; break;
    case 4677: q.chosen_skills_id={37515,37514,37513,37512,28810}; break;
    case 4761: q.chosen_skills_id={37929,29056,29055,37928,37930}; break;
    case 4872: q.chosen_skills_id={38274,29270,29269,38273,38275}; break;
    case 4915: q.chosen_skills_id={38432,29379,29378,38431,38433}; break;
    case 4956: q.chosen_skills_id={38599,38598,38597,38592,29485}; break;
    default: throw std::invalid_argument("missing skill set");
    }
    q.numerical_base={attack,attack+10,defense,350,id==3541?550:300,id==4915?1200:3600};
    return PetFactory::create_pet(q);
}
inline Team team(int a,int b){
    auto t=make_party(PetFactory::create_empty_pet());
    t[0]=unit(a);
    t[1]=unit(b);
    return t;
}
inline void check(bool ok,const char* label){
    std::cerr<<label<<(ok?" OK":" FAIL")<<std::endl;
    failures+=!ok;
}
}
