// 时点一览的异常行动、命中、属性伤害及回合扣减。
// 把无效攻击保底对照放在没有其他锁伤的魔灵王身上，避开萨特的独立分支。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        Game dose(s,side({p12}),side({p4618}));
        dose.turn(skip,3);
        int start=dose.hp();
        dose.turn(potion);
        check(start>0 && dose.hp()-start==250 && dose.pp(0,2)==20 && dose.level(0,4)==0,
              s,"喝王牌体力药剂，不再执行技能",{start,dose.hp(),dose.pp(0,2)});
        Game burn(s,side({p12}),side({p4622}));
        burn.turn(2);
        check(burn.status(0,2)>0 && burn.hp()<burn.full() && burn.level(0,4)==2,
              s,"希拓烧伤扣血仍能高速移动",{burn.status(0,2),burn.hp(),burn.level(0,4)});
        Game ice(s,side({p12}),side({p3740}));
        ice.turn(skip,0);
        int frost=ice.status(0,5), hurt=ice.hp();
        ice.turn(2);
        check(frost>0 && !ice.status(0,5) && ice.hp()<hurt && ice.level(0,4)==2,
              s,"冻伤最后一次扣血且能出招，到期结束",{frost,hurt,ice.hp(),ice.level(0,4)});
        Game general(s,side({p4421}),side({p3022}));
        general.turn(2);
        int pairs=0;
        for(int k=0;k<6;++k)if(general.level(0,k)==1 && general.level(1,k)==-1)++pairs;
        check(pairs==3 && general.hp(1)<general.full(1),s,"长缨破阵命中，赵云三项弱化对应三项强化",
              {general.pet().at("levels"),general.pet(1).at("levels"),general.hp(1)});
        for(int support:{0,1}){
            Game floor(s,support?side({p12,p4706}):side({p12}),side({p3541}));
            floor.turn(0);
            check(floor.full(1)-floor.hp(1)==(support?350:0),s,
                  "魔灵王首登无效，奥菲在后备才给逆命之噬保底",
                  {support,floor.full(1),floor.hp(1)});
        }
        Game angel(s,side({p12}),side({p4355}));
        angel.turn(skip,2);
        check(angel.hp()<angel.full() && angel.shield(1)==300 && angel.pp(1,2)==4,s,
              "圣临巡礼打属性伤害并开盾",{angel.hp(),angel.shield(1),angel.pp(1,2)});
        Game dragon(s,side({p3056}),side({p4712}));
        for(int k=1;k<=4;++k){
            int old=dragon.hp();
            dragon.turn(skip,1);
            check(old-dragon.hp()==250 && dragon.hp()>0 && dragon.hp(1)==dragon.full(1),s,
                  "龙契·惘奇偶属性伤害打中机械系，未死不弹",{k,old,dragon.hp(),dragon.hp(1)});
        }
        dragon.turn(skip,1);
        check(!dragon.hp() && dragon.full(1)-dragon.hp(1)==250,s,
              "机盖致死反弹完整属性伤害，溢出不截断",{dragon.hp(),dragon.full(1),dragon.hp(1)});
        Game guard(s,side({p4500}),side({p4354}));
        guard.turn(3);
        for(int k=2;k<=6;++k){
            guard.turn(skip,3);
            check(k==6 ? guard.hp()<guard.full() : guard.hp()==guard.full(),s,
                  "瓏啸·绛五回合含当轮，第六轮攻击恢复伤害",{k,guard.hp(),guard.full(),guard.pp(1,3)});
        }
    }
    return failed?1:0;
}
