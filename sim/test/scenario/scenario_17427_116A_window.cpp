// 贝狄薇尔次元领域判定看登场时体力。另两种封疗用黎羽幻生，出招成功仍有强化可见。
// 末条对比两种顺序，帝君之罚只打当时未在场的精灵。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        for(auto foe:{p12,p4184,p4275,p4517}){
            int id=Json::parse(foe).at("petId");
            bool dragon=id==4184;
            Game d(s,side({dragon?p4712:p2987}),side({p4618,foe}),1);
            d.turn(skip,3);
            int hit=d.hp();
            d.turn(skip,swapTo(1));
            int before=d.hp(),slot=dragon?2:1,pp=d.pp(0,slot);
            d.turn(slot);
            check(hit>0 && (!dragon||hit<=500) && before<d.full() && d.pp(0,slot)<pp &&
                  (id==12?d.hp()>before:d.hp()==before),s,
                  "对照黎羽幻生能回血，封疗中黎羽幻生、龙契·临不能回血",
                  {id,hit,before,d.hp(),pp,d.pp(0,slot)});
        }
        Game shield(s,side({p4643},true),side({p3740_0_260}));
        shield.turn(2);
        int missing=shield.hp();
        shield.turn(skip,0);
        check(missing<shield.full() && shield.hp()>missing && !shield.shield(1),s,
              "星垂穹仪后接无四泪澥宇浮岚，伤转体生效",{missing,shield.hp(),shield.shield(1)});
        Game entry(s,side({p12,p3550}),side({p12,p4163}));
        entry.turn(skip);
        bool first=entry.view().next_player==s;
        entry.play(swapTo(1),swapTo(1));
        int mid=entry.pet(first?0:1).at("id");
        entry.play(swapTo(1),swapTo(1));
        check(mid==(first?3550:4163) && (first?entry.hp(1)<entry.full(1):entry.hp(1)==entry.full(1)),
              s,"双方中切，晚于帝君换入才看到扣血",{first,mid,entry.hp(1),entry.full(1)});
    }
    return failed?1:0;
}
