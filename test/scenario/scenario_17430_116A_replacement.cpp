// 甲乙两席原件、官方 1605：未令对手掉血时缔笙回复最大体力三分之一。
// 1090、2012、2013。缔笙每轮自己可能回1/3，未击败分支另看帝佛天地一念断自疗。
// 主判定选大威势明王，阵亡让对方剩1体，波克尔电光火石不带回血和追加伤害。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        Game miss(s,side({p3033}),side({p4386}));
        miss.turn(skip,4);
        int hurt=miss.hp(),pp=miss.pp(0,3);
        miss.turn(3);
        check(hurt>0 && hurt<miss.full() && miss.pp(0,3)<pp && miss.hp()>hurt,s,
              "未击败帝佛，天地一念断可以伤害回血",{hurt,miss.hp(),miss.hp(1),pp,miss.pp(0,3)});
        for(int move:{4,1,0}){
            Game d(s,side({p3237,p12}),side({move==4?p4386:p4515}));
            for(int k=0;k<(move==4?3:move==1?2:1);++k)d.turn(skip,move);
            bool dead=!d.hp() && d.hp(1)==1;
            d.play(swapTo(1));
            int action=move?0:2;
            int prev=d.pp(0,action);
            d.turn(action);
            check(dead && d.pp(0,action)<prev && d.hp(1)==(move==4 ? 367 : 1) && !d.level(0,4),s,
                  "大明王断回合后补位仍封，电光火石不能收掉1体或高速移动无强化",
                  {move,dead,prev,d.pp(0,action),d.hp(1),d.level(0,4)});
        }
    }
    return failed?1:0;
}
