// 甲乙两席原件、官方 1605：未令对手掉血时缔笙回复最大体力三分之一。
// 时点一览509，官方1090、2012、2013。阵亡断回合后才给封攻击或攻击/属性技能无效。
// 补位者波克尔用猛禽，封住就不能伤害只剩1体的对手。鹏·万里遨摇则以高速移动检验。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        for(bool king:{false,true})for(int move:{4,1,0}){
            Game g(s,side({king?p3237:p3033,p12}),side({move==4?p4386:p4515}));
            const int rounds=move==4 ? 3 : move==1 ? (king?2:1) : (king?1:2);
            for(int r=0;r<rounds;++r)g.turn(skip,move);
            int before=g.hp(1);
            bool down=g.hp()==0 && (king ? before==1 : g.pp(1,0)==0 && g.pp(1,4)==0);
            g.play(swapTo(1));
            int use=move==0 ? 2 : 3,pp=g.pp(0,use);
            g.turn(use);
            check(down && g.pet().at("id")==12 && g.pp(0,use)<pp && g.hp(1)==(king && move==4 ? 367 : before) && g.level(0,4)==0,
                  s,"阵亡断回合在前，补位者仍被封攻击或封属",
                  {king,move,down,pp,g.pp(0,use),before,g.hp(1),g.level(0,4)});
        }
        Game noKill(s,side({p3033}),side({p4386}));
        noKill.turn(skip,4);
        int old=noKill.hp(1), pp=noKill.pp(0,3);
        noKill.turn(3);
        check(old==1098 && noKill.hp(1)==1098 && noKill.hp()==794 && noKill.pp(0,3)<pp,s,"未击败就不能封住反攻",{old,noKill.hp(1)});
    }
    return failed?1:0;
}
