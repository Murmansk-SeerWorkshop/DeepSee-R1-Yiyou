#pragma once
#include "pets_a_actions.h"
namespace a68 {
using namespace pets_a;
// 常用阵容 第一套栏位，实际技能、觉醒、属性、魂印均由 PetFactory 取库。
// 用直传面板构造血线，之后只提交玩家操作，读客户端公开结果。
inline ElfPet pet(int id, int maximum=1000) {
    BattlePetMessage msg;
    msg.pet_id=id;
    msg.numerical_base={230,230,400,400,300,maximum};
    switch(id){
    case 2987:msg.chosen_skills_id={19102,24640,24638,19100,19103};break;
    case 3407:msg.chosen_skills_id={38408,38407,29361,25584,38409};msg.oracle_on=true;break;
    case 3741:msg.chosen_skills_id={29246,26430,32670,26429,32673};msg.oracle_on=true;break;
    case 4000:msg.chosen_skills_id={38422,38421,29371,38420,38423};break;
    case 4517:msg.chosen_skills_id={36667,28340,28339,36663,36668};break;
    case 4600:msg.chosen_skills_id={37093,28587,28586,37090,37094};break;
    case 4643:msg.chosen_skills_id={37352,28723,28722,37349,37353};break;
    case 4706:msg.chosen_skills_id={37835,37834,28989,28885,28886};msg.oracle_on=true;break;
    case 4766:msg.chosen_skills_id={37910,29046,29045,37909,37911};break;
    case 4930:msg.chosen_skills_id={38484,29420,29419,38483,38485};break;
    case 4995:msg.chosen_skills_id={38549,29464,29463,38548,38550};break;
    case 5000:msg.chosen_skills_id={31142,25679,25678,31140,31143};break;
    default:throw std::invalid_argument("unknown roster");
    }
    return PetFactory::create_pet(msg);
}
inline Team roster(ElfPet first,std::initializer_list<int> rest={}) {
    Team party=make_party(PetFactory::create_empty_pet());
    party[0]=std::move(first);
    int slot=1;
    for(int id:rest)party.at(slot++)=pet(id);
    return party;
}
struct Duel : Match {
    int me,foe;
    Duel(int side,Team left,Team right):Match(side?right:left,side?left:right),me(side),foe(1-side){}
    void act(int mine,int theirs){play(me?theirs:mine,me?mine:theirs);}
    void observe(const char* what,int expected,int actual){
        std::cerr<<"P"<<me<<" "<<what<<" expected="<<expected<<" actual="<<actual
                 <<(expected==actual?" OK":" FAIL")<<std::endl;
        failures+=expected!=actual;
    }
};
}
