// 时点一览护盾结算与晨曦受击回血。消盾与随后的伤害转化分两招验。
// 两边都用波克尔且招式没有吸取和治疗，借低威力电光火石观察晨曦受击能否回满。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        for(bool dawn:{false,true}){
            Game coat(s,side({p12},dawn),side({p12}));
            coat.turn(skip,0);
            check(coat.pp(1,0)==29 && (dawn?coat.hp()==coat.full():coat.hp()<coat.full()),s,
                  "低威力受击晨曦回满，无套保留伤口",{dawn,coat.hp(),coat.full(),coat.pp(1,0)});
        }
        Game d(s,side({p12}),side({p3740}));
        int first=d.shield(1);
        d.turn(0);
        check(first==400 && d.shield(1)>0 && d.shield(1)<first && d.hp(1)==d.full(1),
              s,"沧岚开局400盾，先减盾不扣体力",{first,d.shield(1),d.hp(1)});
        d.turn(0); d.turn(3); d.turn(3);
        int thin=d.shield(1);
        d.turn(0);
        int hit=d.hp(1),blood=d.hp();
        check(thin>0 && !d.shield(1) && hit<d.full(1),s,
              "最后一层盾不足抵掉全部红伤，归零且体力下降",{thin,d.shield(1),hit});
        d.turn(0);
        check(!d.shield(1) && d.hp(1)>hit && d.hp()<blood,s,
              "破盾后再攻击被挡，战阶末回体并造成固伤",{hit,d.hp(1),blood,d.hp()});
    }
    return failed?1:0;
}
