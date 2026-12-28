// effect_icon 1717 + 1806。只看双方面板、合法动作和下一手实际出招。
// 时点依 Fight Lab《时点一览》通用攻击后早于自然扣 PP，术语二封效果留红伤。
#include "add05_match.h"
#include "../../src/server/legal_actions.cpp"
using namespace add05;
namespace {
constexpr int pass = kPass;
ElfPet pig(){
    return build(4503,2108,{10366,10391,21325,36575,36579},350);
}
ElfPet tree(){
    return build(4600,2197,{37093,28587,28586,37090,37094},300);
}
void points(Match& m,std::array<int,5> want){
    auto v=server::compute_legal_actions(m.ctx(),0);
    for(int i=0;i<5;i++){
        eq(2108,false,"PP槽"+std::to_string(i),want[i],pp(m,0,i));
        check("技能按钮",v.skills.at(i).usable==(want[i]>0));
    }
}
bool canSwap(Match& m){return server::compute_legal_actions(m.ctx(),1).pets.at(1).usable;}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    {
        Match m(pig(),rival());
        m.play(pass,pass);
        check("首发攻防+2",m.level(0,0)==2 && m.level(0,2)==2 && level_sum(m,0)==4);
        check("有强化可换",canSwap(m));
        m.play(3,pass);
        check("先三清自身强化",level_sum(m,0)==0);
        check("无强化锁切",!canSwap(m));
        points(m,{35,30,30,5,6});
        m.play(pass,pass);
        check("锁切到期",canSwap(m));
        m.play(pass,11);
        check("换人实际成功",m.front(1)["id"]==3);
    }
    for(bool empty:{true,false})for(bool own:{true,false}){
        auto a=tree(); a.hp=4123;
        a.skills[1].pp=empty?0:3;
        auto b=pig(); b.numericalBase[NumericalPropertyIndex::HP]=5100;b.hp=3200;
        auto group=lineup(a);group[1]=b;
        Match m(group,lineup(rival()));
        m.play(11,pass);
        check("主动下场库坦继承体力与上限",m.hp(0)==4123 && m.front(0)["maxHp"]==6000);
        check("换入回合攻防",m.level(0,0)==2 && m.level(0,2)==2);
        points(m,{5,empty?0:3,5,6,5});
        m.play(own?3:pass,own?pass:1);
        check("任意一方使用后按同步PP流血",m.status(1,16)==empty);
        if(empty)points(m,{5,0,5,own?5:6,5});
        else points(m,{35,30,30,own?5:6,6});
        int before=m.level(1);
        m.play(pass,1);
        check("次轮属性附效",m.level(1)==before+(empty?2:0));
    }
    {
        auto a=pig(); a.skills[2].pp=1;
        Match m(a,rival());m.play(2,pass);
        check("余1出手后先恢复再自然扣费",!m.status(1,16)&&pp(m,0,2)==29);
        int hp=m.hp(0);m.play(pass,2);
        check("破防重击留红伤不降防",m.hp(0)<hp&&m.level(0,2)==4);
        m.play(pass,pass);m.play(pass,1);
        check("空过不续封",m.level(1)==2);
    }
    {
        auto a=pig();a.skills[0].pp=0;
        Match m(a,tree());m.play(pass,2);
        check("大数一次免疫后按未触发恢复",!m.status(1,16));
        points(m,{35,30,30,6,6});
        m.play(pass,1);check("免疫补偿次轮封效",level_sum(m,1)==0);
    }
    {
        auto a=pig();a.skills[0].pp=0;
        Match m(a,rival());m.play(11,1);m.play(1,1);
        check("场下不触发",!m.status(1,16)&&m.level(1)==4);
        m.play(10,1);
        check("再次上场接对手同轮出招",m.status(1,16));
    }
    return finish();
}
