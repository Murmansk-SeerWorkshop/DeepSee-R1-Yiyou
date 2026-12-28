// 113共因：1294必须先消到目标，再看异常有没有落地。星皇之佑挡异常；
// 坦普瑞T1魂渡契约造强化，T2实际清掉，1294与坦普瑞争先。两条招都只剩1PP。
// 1187没控住会断回合，1294的一次性回合末补偿没有“N回合内”持续窗口。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}) for(int attack:{0,3}){
        Game d(s,side({p4387,p3291}),side({p4697}));
        d.turn(2);
        int initial=d.level(0,4),prior=d.pp(0,attack);
        d.turn(attack,2);
        bool clean=initial>0 && !d.level(0,4) && d.panel().at("abnormalStates").empty();
        check(clean && prior==1 && d.pp(0,attack)==1 && d.pp(1,2)<5 &&
              (s==0 ? d.hp()<d.full() : d.hp()==d.full()),s,
              "真消强，免异常，坦普瑞与1294同轮按房主先结算",
              {attack,initial,d.level(0,4),d.panel().at("abnormalStates"),prior,d.pp(0,attack),
               d.hp(),d.full(),d.hp(1)});
    }
    return failed?1:0;
}
