#pragma once
// 用正式对战的玩家快照，每场重新开局。非负数为技能槽，-1 空过，-2 起为换上队员位置。
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
namespace group68c {
using Json=nlohmann::json;
constexpr int skip=-1;
inline int swapTo(int slot){return -2-slot;}
struct Duel {
    LocalBattleControl control;
    LocalBattleControl::Id id;
    int side;
    Duel(int s, const char* a, const char* b):side(s){
        std::array<fix42::Side,2> teams;
        teams[s].party=a;
        teams[1-s].party=b;
        id=fix42::open(control,teams,68);
    }
    void act(int move){
        int who=control.inspect(id).value().next_player;
        using A=BattleCloneAction;
        auto op=move==skip?A::Skip:move<0?A::ChoosePet:A::SelectSkill;
        auto result=control.submit(id,who,op,move==skip?0:move<0?-move-2:move);
        if(!result.primary)throw std::runtime_error(result.primary.error);
    }
    void turn(int a,int b=skip){
        for(int i=0;i<2;++i)act(control.inspect(id).value().next_player==side?a:b);
    }
    Json panel(bool foe=true) const{
        auto v=control.inspect(id).value();
        return Json::parse(v.state_json).at((foe?1-side:side)?"player1":"player0");
    }
    int hp(bool foe=true) const{return panel(foe).at("pet").at("hp");}
    int status(int code) const{
        auto p=panel();
        for(auto& x:p.at("abnormalStates"))if(x.at("id")==code)return x.at("remaining");
        return 0;
    }
};
}
