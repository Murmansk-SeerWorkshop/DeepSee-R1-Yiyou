// 时点7、21–36、51–53、70–79；天启星魂篇星启、神罗1746、灵巢2193。
// 先手只看谁被打倒、谁还来得及用掉PP。第4回合两边都只剩一次电光火石可收掉的血。
#include "duel_116A.h"
using namespace timing116;
int main(){
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}){
        Game opening(s,side({p4677}),side({p12}));
        check(opening.status(0,34)==2,s,"首个操作前天启星魂已持两轮星哲",{opening.status(0,34)});
        opening.turn(skip,2);
        check(opening.status(0,34)==1 && opening.level(1,4)==2 && opening.pp(1,2)==19,
              s,"正PP出招，回合末星哲扣一次",{opening.status(0,34),opening.level(1,4),opening.pp(1,2)});
        Game swap(s,side({p12,p4169}),side({p12}));
        // 先提交者若为甲，乙选招前应已能看见新宠。
        bool first=swap.view().next_player==s;
        swap.play(swapTo(1),1);
        int seen=swap.pet().at("id");
        bool handed=swap.view().next_player==(first?1-s:s);
        swap.play(swapTo(1),1);
        int arrival=swap.level(0,4);
        swap.turn(skip,1);
        check(handed && seen==(first?4169:12) && swap.pet().at("id")==4169 &&
              arrival==0 && swap.level(0,4)==-1 && swap.pp(1,1)<20,s,
              "中切交出本轮行动，神罗登场免吹飞，下一轮可弱化",
              {first,seen,arrival,swap.level(0,4),swap.pp(1,1)});
        Game sleep(s,side({p12}),side({p4599}));
        sleep.turn(0);
        int sleeping=sleep.status(0,8), pp=sleep.pp(0,2);
        sleep.turn(2);
        bool held=sleep.pp(0,2)==pp && !sleep.level(0,4);
        sleep.turn(2);
        check(sleeping>0 && held && sleep.level(0,4)==2 && sleep.pp(0,2)<pp,
              s,"电光火石触发命起催眠，睡中未出招，醒后高速移动",
              {sleeping,held,pp,sleep.pp(0,2),sleep.level(0,4)});
        Game host(s,side({p3577}),side({p3577}));
        host.turn(1,1); host.turn(3,3);
        check(host.pp(s,3)==19 && host.pp(1-s,3)==20,s,
              "双方无始源光同档必先，房主璨星断刃抢先",{host.pp(s,3),host.pp(1-s,3)});
        // 官方刻印42702有速度，42716无速度。
        for(int last:{0,3}){
            Game speed(s,side({p12}),side({p12_0_260}),3);
            speed.turn(3,3); speed.turn(3,3);
            int pp=speed.pp(0,last);
            speed.turn(last,3);
            check(speed.hp(1)>0 && (last==0 ? speed.pp(0,last)<pp : !speed.hp() && speed.pp(0,last)==pp),
                  s,"不同速度同招高速方先，低速改先制可先出手",
                  {last,speed.hp(),speed.hp(1),pp,speed.pp(0,last)});
        }
        int win=0;
        for(int seed:{3,5}) {
            for(int mode:{0,1,2}) {
                Game fast(s,side({p12}),side({p12}),seed);
                for(int k=0;k<3;++k)fast.turn(3,3);
                int a=fast.hp(),b=fast.hp(1);
                fast.turn(0,mode==0?0:mode==1?3:2);
                if(!mode && fast.hp()>0)++win;
                check(a>0 && b>0 && (mode ? fast.hp()==a && fast.hp(1)==0 &&
                      fast.pp(1,mode==1?3:2)==(mode==1?12:20) :
                      (fast.hp()==0)!=(fast.hp(1)==0)),s,
                      "等速电光火石或先制压猛禽、高速移动；倒下者不能临时加速抢先",
                      {seed,mode,a,b,fast.hp(),fast.hp(1)});
            }
        }
        check(win==1,s,"同招同速两个种子双方各有先手",{win});
    }
    return failed?1:0;
}
