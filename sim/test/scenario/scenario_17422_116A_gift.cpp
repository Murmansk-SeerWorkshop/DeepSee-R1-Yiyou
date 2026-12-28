// 术语一104，时点370–372。魂印星皇之赐在技能封疗结束后，不应被次元领域、命运之轮或铃熙封掉。
// 佩洛开局打低波克尔，次轮中切，后续选择高速移动或空过。只看体力、已消耗的PP和被清空的技能槽。
#include "duel_116A.h"
using namespace timing116;
int main() {
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}) {
        for(auto foe:{p4184,p4275,p4517}) {
            const int id=Json::parse(foe).at("petId");
            Game d(s,side({p12,p3291}),side({p4618,foe}),id==4275?1:68);
            d.turn(skip,3);
            int start=d.hp();
            d.turn(skip,swapTo(1));
            int swap=d.hp();
            bool visible=id!=4275 || d.pp(0,3)==0;
            d.turn(2);
            check(start>0 && start<500 && visible && swap>start && d.hp()>swap && d.level(0,4)>0,
                  s,"封技能回血不封星皇之赐，换入轮和出招轮都应回血",{id,start,swap,d.hp(),d.level(0,4)});
        }
        Game potionGame(s,side({p12,p3291}),side({p4618,p4184}));
        potionGame.turn(skip,3);
        int hurt=potionGame.hp();
        potionGame.turn(potion,swapTo(1));
        check(potionGame.hp()-hurt>250,s,"王牌体力药剂250之外还有星皇之赐",{hurt,potionGame.hp()});
    }
    return failed?1:0;
}
