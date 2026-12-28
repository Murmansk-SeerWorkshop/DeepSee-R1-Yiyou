// 时点一览438–443。光之边际没有清到强化、弱化、护盾时，1294回合末吸取。
// 相术·心结只有1PP，用完当轮即可触发坦普瑞回复。先回复时满体溢出，随后吸取一定留下伤口。
// 对照只点光之边际，及剥茧抽丝还剩PP时，坦普瑞均不应回复。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        for(int action:{skip,1,0,3}){
            Game d(s,side({p4387}),side({p4697}));
            int prior=d.pp(0,action<0?0:action);
            d.turn(action,2);
            bool empty=action>=0 && prior==1;
            bool recovered=empty && s==1;
            check(d.pp(1,2)<5 && (empty?d.pp(0,action)==1:true) &&
                  (recovered?d.hp()==d.full():d.hp()<d.full()),s,
                  "1294与坦普瑞同拍先房主，只有缺PP且后回才满体",
                  {action,prior,d.pp(0,action<0?0:action),d.hp(),d.full(),d.hp(1),d.pp(1,2)});
        }
    }
    return failed?1:0;
}
