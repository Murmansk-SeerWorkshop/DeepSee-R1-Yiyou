// 通过正式出招激活破盾、反伤、连续吸取和异常免疫。每次只摘掉一个词条。
#include "add13_compare.h"
using namespace add13;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    int bad=0;
    auto check=[&](const char* name,bool ok){std::cerr<<"WINDOW "<<name<<(ok?" OK":" FAIL")<<std::endl;bad+=!ok;};
    {
        auto p=host(4147,2522,{34694,27395,27396,34697,38437},600,6000);
        auto q=foe(100,60000,3200);
        Duel m(p,q),n(without(p,1,1754),q);
        m.turn(1,0);n.turn(1,0);
        check("1754 破盾固伤",m.front(0)["shield"]==0&&m.hp(1)+400==n.hp(1));
        for(int i=0;i<2;++i){
            int x=m.hp(1),y=n.hp(1);m.turn(3);n.turn(3);x-=m.hp(1);y-=n.hp(1);
            std::cerr<<"1754 hit "<<i<<" on "<<x<<" off "<<y<<std::endl;
            check("1754 仅翻倍一次",x>0&&y>0&&(i?x*2<y*3:x*2>y*3));
        }
    }
    {
        auto a=host(4184,1935,{27494,27495,34890,34894,34895},600,6000);
        auto q=foe(150,90000);Duel m(a,q),n(without(a,0,1077),q);
        for(auto r:{&m,&n}){r->turn(pass,2);r->turn(0,0);}
        check("1077 神秘守护免疫",!m.status(1,19));
        // 地王 M4-4：仅首轮拍打触发反控，免疫后封第2、3轮。高速移动不续封。
        for(int turn=2;turn<=7;++turn){
            m.turn(pass,1);n.turn(pass,1);
            check("1077 续封和到期",m.level(1)==std::clamp(2*(turn-3),0,6)&&n.level(1)==std::min(6,2*(turn-1)));
        }
    }
    {
        auto a=host(3941,2220,{26922,26921,33695,33697,37241},600,9000);
        auto q=foe(150,60000);Duel m(a,q),n(without(a,0,1188),q);
        m.turn(0);n.turn(0);
        // 实测窗口内对方用属性技，无受攻补吸。
        check("1188 空过不吸取",m.hp(1)==60000&&n.hp(1)==60000);
        m.turn();n.turn();
        check("1188 次回合仍无攻击",m.hp(1)==60000&&n.hp(1)==60000);
        Duel x(a,q),y(without(a,0,1188),q);x.turn(0,0);y.turn(0,0);
        check("1188 受击诅咒",x.status(1,23)&&!y.status(1,23));
    }
    {
        auto a=host(4184,1935,{29019,27495,34890,34894,34895},600);
        auto t=make_pet(2,"超能稳定针",{19042,20017,10004,10001,10006},120,80,90000);
        Duel m(a,t),n(without(a,0,2229),t);
        for(auto r:{&m,&n}){r->turn();r->turn(0,0);r->turn();}
        check("2229 断回合重开领域",m.front(0)["shield"]==0&&n.front(0)["shield"]==500);
        m.turn();check("2229 新领域结算",m.front(0)["shield"]==500);
    }
    {
        auto p=host(4147,2522,{34694,27395,27396,34698,38437},600,12000);
        p.hp=6000;
        auto t=make_pet(2,"毒粉",{20020,10004,10001,10006,10005},150,90,24000);
        Duel m(p,t);m.turn(pass,0);
        check("2522 先有中毒",m.status(0));
        auto old=m.hp(0);m.turn(1);
        check("2522 净回血解毒加一",m.hp(0)>old&&!m.status(0)&&m.level(0)==1);
    }
    {
        auto a=host(4187,1781,{34901,27499,27500,34903,34906},600,6000);
        auto b=foe(120,18000,3600);
        Duel x(a,b),y(without(a,0,1249),b);
        for(auto r:{&x,&y})r->turn(pass,0);
        check("1249 目标已失明",x.status(1,20)&&y.status(1,20));
        x.turn(0);y.turn(0);
        check("1249 额外百分比和回复等量",x.hp(1)<y.hp(1)&&x.hp(0)-y.hp(0)==y.hp(1)-x.hp(1));
    }
    REQUIRE(bad==0);
}
