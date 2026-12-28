#pragma once
#include "duel_68C.h"
#include "teams_116A.h"

namespace timing116 {
using group68c::Json;
using group68c::skip;
using group68c::swapTo;
constexpr int potion = -20;

inline fix42::Side side(std::initializer_list<const char*> pets, bool dawn=false) {
    auto party = Json::array();
    for (auto pet:pets) party.push_back(Json::parse(pet));
    fix42::Side team;
    team.party = Json{{"party",party}}.dump();
    if (dawn) team.parts = {1301035,1301036,1301037,1301038};
    return team;
}

struct Game {
    LocalBattleControl control;
    LocalBattleControl::Id id;
    int s;
    Game(int seat, fix42::Side a, fix42::Side b, unsigned seed=68):s(seat) {
        std::array<fix42::Side,2> teams;
        teams[s]=a;
        teams[1-s]=b;
        id=fix42::open(control,teams,seed);
    }
    auto view() const {return control.inspect(id).value();}
    Json panel(int i=0) const {return Json::parse(view().state_json).at((i^s)?"player1":"player0");}
    Json pet(int i=0) const {return panel(i).at("pet");}
    int hp(int i=0) const {return pet(i).at("hp");}
    int full(int i=0) const {return pet(i).at("maxHp");}
    int pp(int i,int slot) const {return pet(i).at("skills").at(slot).at("pp");}
    int level(int i,int k) const {return pet(i).at("levels").at(k);}
    int status(int i,int ab) const {
        auto p=panel(i);
        for (auto& a:p.at("abnormalStates")) if(a.at("id")==ab) return a.at("remaining");
        return 0;
    }
    int shield(int i=0) const {
        // 对战室 fullstate 面板的护盾（src/server/room.cpp），只读取在场精灵。
        auto state=Json::parse(control.context(id)->getFullStateJson());
        auto& team=state.at((i^s)?"player1":"player0");
        return team.at("party").at(team.at("onStage").get<int>()).at("shield");
    }
    void play(int a,int b=skip) {
        const int actor=view().next_player;
        const int move=(actor==s?a:b);
        using A=BattleCloneAction;
        auto action=move==potion?A::UseMedicine:move==skip?A::Skip:move<0?A::ChoosePet:A::SelectSkill;
        // fix42::robot的药品按编号升序，索引1为300656王牌体力药剂。
        auto result=control.submit(id,actor,action,move==potion?1:move==skip?0:move<0?-move-2:move);
        if (!result.primary) throw std::runtime_error(result.primary.error);
    }
    void turn(int a,int b=skip) {play(a,b);play(a,b);}
};
inline int failed=0;
inline void check(bool result,int s,const char* label,const Json& got) {
    std::cout<<(result?"合格 ":"FAIL ")<<"甲方座位="<<s<<" "<<label<<" 实际="<<got<<std::endl;
    failed+=!result;
}
}
