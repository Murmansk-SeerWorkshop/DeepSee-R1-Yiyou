// 实测：未消除不补，消除后异常未生效才补。
// 191 第四轮由月下伏施加焚烬。它没有魔像朽前尘的1169自行清除，回弹可在整轮之后验证。
#include "add13_compare.h"
using namespace add13;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    int bad=0;
    auto check=[&](const char* name,bool ok){std::cerr<<"INTERACT "<<name<<(ok?" OK":" FAIL")<<std::endl;bad+=!ok;};
    for(auto [p,s,k]:std::vector<std::array<int,3>>{
        {3941,2220,26921},{3941,2220,28668},{4147,2522,27396},{4184,1935,27494},{4187,1781,27499}}){
        auto a=host(p,s,{k,20017,20050,20027,20023},600,12000);
        a.hp=6000;
        auto t=make_pet(2,"月下伏",{37526,10001,10004,10005,10006},120,100,90000);
        Duel m(a,t),n(without(a,0,191),t);
        for(auto r:{&m,&n}){r->turn(0);r->turn();r->turn();r->turn(pass,0);}
        std::cerr<<"INTERACT move "<<k<<std::endl;
        check("191 第四轮反弹",m.status(1,22)&&!m.status(0,22)&&!n.status(1,22)&&n.status(0,22));
    }
    for(int k:{34694,37963}){
        auto a=host(4147,2522,{k,27395,27396,34698,38437},600,18000);
        auto t=foe(100,18000);
        Duel m(a,t),n(without(a,0,1398),t);m.turn(0);n.turn(0);
        check("1398 无提升不补冰封",!m.status(1,15)&&!n.status(1,15));
    }
    {
        auto p=host(4147,2522,{27394,34696,34697,37963,34699},600,6000);
        auto q=make_pet(2,"风神庇护",{21985,10004,20017,20050,20027},100,90,30000);
        Duel m(p,q),n(without(p,0,1393),q);
        m.turn(pass,0);n.turn(pass,0);m.turn(0);n.turn(0);
        check("1393 免弱时直接扣三分之一",m.level(1)==0&&n.hp(1)-m.hp(1)==10000);
    }
    {
        auto p=host(4184,1935,{34890,29019,38461,34894,34895},600,9000);
        p.hp=4000;
        auto q=foe(100,12000);q.hp=500;
        Duel m(p,q);m.turn(pass,0);
        // 按最大体力 12000 的 1/3 回 4000，再扣这一回合挨的一下。
        check("1935 残血也回满三分之一",m.hp(1)==0&&m.hp(0)>7000&&m.hp(0)<=8000);
    }
    {
        auto a=host(4184,1935,{34890,29019,38461,34894,34895},600);
        auto h=host(3291,903,{10004,20017,20050,20027,20023},120,12000);
        // 星皇篇 267：保持双方同等残血，免得 300 被空过回复顶到上限。
        h.hp=6000;
        h.shield_bank_.add(1,9000,1754,0);
        Duel m(a,h),n(without(a,4,1668),h);m.turn(4);n.turn(4);
        check("1668 星皇免固则真伤",n.hp(1)-m.hp(1)==300);
    }
    REQUIRE(bad==0);
}
