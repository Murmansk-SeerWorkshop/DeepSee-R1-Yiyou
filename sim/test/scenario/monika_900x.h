#pragma once
#include <entities/pet_factory.h>
#include <abnormal-system/abnormal-types.h>
#include "scenario_harness.h"
namespace monika_cases {
using namespace scenario;
using A = BattleFsm::ActionType;
inline ElfPet member(bool monika=false, int speed=300, int attack=600) {
    auto p = make_pet(monika?3711:1,monika?"圣光莫妮卡":"队友",
        {10003,29299,10001,36012,10004},speed,attack,100000,
        monika?SoulMark(2492,"神","圣光莫妮卡觉醒"):SoulMark{});
    for (auto& s:p.skills) s.must_hit=1;
    p.elementalAttributes={8,0};
    return p;
}
inline void turn(ScenarioBattle& b,A a,int i,A d,int j) {
    b.submit_operation(0,a,i);
    b.submit_operation(1,d,j);
    b.drive();
}
inline bool silent(ScenarioBattle& b) {
    return b.ctx().has_active_abnormal_status(1,static_cast<int>(AbnormalStatusId::Silence));
}
inline auto team(int count) {
    auto own=make_party(member());
    own[5]=member(true);
    for(int i=0;i<count;++i) own[i].skills[2].pp=0;
    return own;
}
// 5 位队友分别交接一个耗尽的技能，再以繁嚣此寂补律。
inline void transfer(ScenarioBattle& b) {
    b.start();
    for(int i=0;i<5;++i) {
        if(i) turn(b,A::CHOOSE_PET,i,A::SELECT_SKILL,2);
        turn(b,A::CHOOSE_PET,5,A::SELECT_SKILL,2);
    }
    turn(b,A::SELECT_SKILL,1,A::SELECT_SKILL,2);
}
}
