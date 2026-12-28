// 509的两个阵亡方、缔笙魂印1605及技能1090。使用1体时的生死、攻击附带自疗、反伤和PP。
// 霍光2012和2013检查补位后首轮与下一轮。大明王压至1体，帝佛清空全PP。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        for(bool king:{false,true}){
            for(int skill:{0,1,4}){
                Game g(s,side({skill==4?p4386:p4515}),side({king?p3237:p3033,p12}));
                int n=skill==4?3:skill==1?(king?2:1):(king?1:2);
                for(int j=0;j<n;++j)g.turn(skill);
                bool death=!g.hp(1) && (king?g.hp()==1:g.pp(0,0)==0 && g.pp(0,4)==0);
                g.play(skip,swapTo(1));
                int take=skill==4?3:skill==0?2:0;
                int old=g.hp(),pp=g.pp(1,take);
                g.turn(skip,take);
                bool acted=g.pp(1,take)<pp;
                // 猛禽若有伤害会反噬波克尔。1体的缔笙活到战阶末且对手没掉血，按魂印回血。
                bool win=skill==4 ?
                    (g.hp(1)==g.full(1) && (king?g.hp()>old:g.hp()==old)) :
                    (g.hp()==old && g.level(1,4)==0);
                check(death && acted && win,s,"先结阵亡印，再判补位首轮招式与战阶末续航",
                    {king,skill,death,pp,g.pp(1,take),old,g.hp(),g.hp(1),g.level(1,4)});
                if(skill!=4 && !g.view().terminal){
                    g.turn(skip,take);
                    check(skill==0?g.level(1,4)==2:g.hp()<old,s,"霍光只封下回合，到期可行动",
                          {king,skill,g.level(1,4),g.hp()});
                }
            }
        }
    }
    return failed?1:0;
}
