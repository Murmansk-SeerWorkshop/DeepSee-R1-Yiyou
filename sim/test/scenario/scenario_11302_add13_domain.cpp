// 实测：未消除不补，消除后异常未生效才补。
// 1935 两领域，2229 被断，1666 连击，1667 束缚；断言公开结算。
#include "add13_play.h"
using namespace add13;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto knight=host(4184,1935,{34890,29019,38461,34894,34895});
    for(bool bench:{false,true}){
        Duel m(knight,foe(),bench);
        int n=m.sum(1);
        m.turn(0);
        expect("1935 先手",m.sum(1)==n-10);
        if(!bench)m.turn();
        m.turn();
        expect("1935 领域结束",m.front(0)["shield"]==500&&m.front(0)["cover"]==500);
        m.turn(0);
        expect("1666 领域外连击",m.hp(1)<12000);
    }
    {
        auto a=knight;a.hp=3000;Duel m(a,foe());
        m.turn(1);expect("2229 施放强化",m.level(0)==1&&m.level(0,5)==1);
        expect("1635 立即回血",m.hp(0)==3500);
        m.turn(2);expect("2229 持续强化",m.level(0)==2);
        expect("1423、1471 未消到均不补血",m.hp(0)==3500);
        m.turn(3);m.turn(4);
        expect("1667 束缚",m.status(1,28));
    }
    {
        auto a=knight;a.skills[2].pp=0;Duel m(a,foe());
        m.turn(2);
        expect("2539 零PP",m.hp(1)<12000&&m.pp(0,2)==0);
    }
    auto other=host(4184,1935,{27494,27495,27493,34892,34893});
    {
        Duel m(other,foe());m.turn(1,0);
        expect("1283 先攻翻倍",m.level(0)==2);
        m.turn(2);expect("4 攻速",m.level(0,0)==4&&m.level(0)==3);
        m.turn(3);m.turn(4);
        expect("514 612 伤害",m.hp(1)<12000);
    }
    {
        auto a=other;a.hp=2000;Duel m(a,foe());m.turn(0);
        expect("971 低血吸取",m.hp(0)==6000&&m.hp(1)==4000);
    }
    {
        auto q=foe();q.hp=500;Duel m(knight,q);m.turn(pass,4);
        expect("1935 次元封疗",m.hp(1)==500);
    }
}
