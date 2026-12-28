// 只读阵容与逐轮面板。互为对照时控制被动回血、先后手和真实命中条件。
#include "add13_compare.h"
using namespace add13;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    int bad=0;
    auto check=[&](const char* name,bool ok){std::cerr<<"ISOLATE "<<name<<(ok?" OK":" FAIL")<<std::endl;bad+=!ok;};
    {
        auto p=host(4147,2522,{34694,27395,27396,34698,38437},600);
        auto q=foe();q.hp=50;
        Duel m(p,q),n(without(p,4,1040),q);m.turn(4);n.turn(4);
        // 实测。
        // 1040 的补偿只在未击败时判定，击败后两组均无额外强化。
        check("1040 击败不补偿",!m.hp(1)&&!n.hp(1)&&!m.level(0)&&!n.level(0));
    }
    {
        auto p=host(4147,2522,{34694,27395,27396,34698,38437},700,18000);
        auto q=make_pet(2,"风萧影抖",{29005,10004,10001,10005,20017},200,90,18000);
        Duel m(p,q),n(without(p,3,1508),q);
        m.turn(pass,0);n.turn(pass,0);m.turn(3);n.turn(3);
        check("1508 无后续回血时实际穿盔",m.hp(1)<18000&&n.hp(1)==18000&&m.level(1)==0&&n.level(1)==1);
    }
    {
        auto p=host(4147,2522,{34698,34697,27395,27396,34699},120,24000);
        auto t=make_pet(2,"灵魂衰弱",{27498,20017,10004,10001,10006},350,90,36000);
        Duel m(p,t),n(without(p,0,1083),t);
        m.turn(0,0);n.turn(0,0);
        check("1083 后手未受反馈",m.first()==1&&m.hp(0)==24000&&n.hp(0)<24000);
        m.turn(1);n.turn(1);
        check("1083 清除后仍无反馈",m.hp(0)==24000&&n.hp(0)<24000);
    }
    {
        auto p=host(4187,1781,{34901,27499,27500,29399,34906},600);
        auto q=make_pet(2,"消强",{19740,20017,10004,10001,10006},150,90,90000);
        for(int k:{19740,37239}){
            q.skills[0]=Skills(k);Duel m(p,q),n(without(p,1,573),q);
            for(auto r:{&m,&n}){r->turn(2);r->turn(1);r->turn(pass,0);}
            check("573 消强与吸强均使对方疲惫",m.status(1,7)&&!n.status(1,7)&&m.level(0)==n.level(0));
        }
    }
    {
        auto p=host(4147,2522,{34694,27395,27396,34698,38437},600,6000);
        auto t=foe(100,24000);
        Duel x(p,t),y(without(p,4,1885),t);
        x.turn(4);y.turn(4);
        check("1885 吸取与移除",y.hp(1)-x.hp(1)==8000);
    }
    {
        auto p=host(4187,1781,{34901,27499,27500,34903,34906},600);
        p.hp=2000;Duel m(p,foe());m.turn(0);
        check("1249 普通回复半额",m.hp(0)>2000&&std::abs((12000-m.hp(1))-(m.hp(0)-2000)*2)<=1);
    }
    {
        auto p=host(4184,1935,{29019,27495,34890,34894,34895},600);
        auto q=foe(100,90000);
        for(int slot:{0,1}){
            Duel m(p,q),n(without(p,slot,776),q);m.turn(slot);n.turn(slot);
            for(int i=0;i<3;++i){
                int x=m.hp(1),y=n.hp(1);m.turn(2);n.turn(2);x-=m.hp(1);y-=n.hp(1);
                check("776 同一招两轮与第三轮",x>0&&y>0&&(i<2?x>y:x==y));
            }
        }
    }
    REQUIRE(bad==0);
}
