// 对神兵器肯扎特篇 M1–5。无魂印隔离技能，指定真实学招和对照技。
#include "swarm66D.h"
using namespace swarm66;
int main(){
    init();
    for(bool up:{false,true}){
        Duel m(make(4749,ken,false),foe(300,6000,0,{10004,20010,28043,14022,10037}));
        if(up)m.play(pass,1);
        m.play(pass,2);m.play(0,0);
        check("1508 穿盔",1,m.hp(1)<6000);check("794 消强",0,m.level(1,0));
        // 社区总账 Wave D 第253行：先手不封攻。仅794消强成功能挡两轮。
        check("先手只有794能挡",up,m.hp(0)==3000);
        m.play(pass,0);check("794 挡次轮",up,m.hp(0)==3000);
        int hp=m.hp(0);m.play(pass,0);check("794/1799 次数耗尽",1,m.hp(0)<hp);
    }
    for(bool immune:{false,true}){
        Duel m(make(4749,ken,false),foe(800,6000,0,{10630,20050,21749,14022,10037}));
        if(immune)m.play(pass,1);
        m.play(0,0);check("1799 后手害怕",!immune,m.status(1,6));
        if(immune){int hp=m.hp(0);m.play(pass,0);check("1799 免控补偿",hp,m.hp(0));}
    }
    {
        auto e=foe(100,6000,0,{10004,20010,21749,14022,10037},20);
        set_crit_sixteenths(e,16);
        Duel m(make(4749,{10445,29025,29026,37882,37883},false),e);
        m.play(1,4);check("692 免暴",3000,m.hp(0));check("692 反扣",1,m.hp(1)<5700);
        m.play(pass,4);m.play(pass,4);check("692 三回合",3000,m.hp(0));
        m.play(pass,4);check("692 过期",1,m.hp(0)<3000);
    }
    {
        Duel m(make(4749,{10445,29025,29026,37882,37883},false,400,6000,20),foe());
        m.ctx().getPet(0).hp=500;
        for(int i=0;i<5;i++){
            m.play(i?0:1,2);
            check("48 四轮",i==4,m.status(0,2));
            if(i<4)check("923 四轮",800+i*300,m.hp(0));
        }
    }
    {
        Duel m(make(4749,ken,false,100),foe(400,6000,0,{17665,20010,21749,14022,10037},50));
        m.play(3,pass); // 1218 提供怒雷惊天 781 必须成功消除的回合效果。
        m.play(pass,0);int hp=m.hp(0);
        m.ctx().getPet(0).hp=1000;
        m.play(1,pass);check("1794 无效回半",2500,m.hp(0));
        m.play(pass,4);int first=2500-m.hp(0);m.play(pass,4);
        check("1794 仅一次减半",1,hp<3000&&first>0&&(2500-first-m.hp(0))>first*1.6);
    }
    for(int hp:{3000,1000,2900}){
        Duel m(make(4749,ken,false),foe());m.ctx().getPet(0).hp=hp;
        m.play(2,pass);all(m,0,hp==3000?2:1,"893");
        check("1695 实回等量或满体",hp==3000?5250:hp==1000?5000:5900,m.hp(1));
        check("1695 自回",hp==1000?2000:3000,m.hp(0));
    }
    for(bool immune:{false,true}){
        Duel m(make(4749,ken,false),foe(200,6000,0,{10004,20050,21749,14022,10037}));
        if(immune)m.play(pass,1);
        m.play(2,0);check("1228 受击异常",!immune,m.status(1));
        if(immune){m.play(pass,0);check("1228 断回合后可控",1,m.status(1));}
    }
    for(bool weak:{false,true}){
        Duel m(make(4749,{10445,29025,29026,37882,37883},false,100),foe(800));
        if(weak)m.play(pass,3);
        m.play(3,1);check("881 负等级先三",!weak,m.first());check("733 反弱",weak,m.level(0,2));
        check("733 瘫痪",weak,m.status(1,19));
        if(!weak)for(int turn=1;turn<=3;++turn){m.play(0,1);check("1218 两轮先制",turn==3,m.first());}
    }
    {
        auto physical=make(4749,ken,false,400,3000,300);
        auto low=physical;
        for(auto n:{&low.numericalBase,&low.numericalProperties})(*n)[NumericalPropertyIndex::SPECIAL_ATTACK]=20;
        Duel a(physical,foe()),b(low,foe());a.play(3,pass);b.play(3,pass);
        check("2220 借高物攻",a.hp(1),b.hp(1));
    }
    for(bool immune:{false,true}){
        // 免弱需在 1922 消回合后仍在。天狐·勾玉魂印 364 天生免弱，白雾两支另见 15312。
        Duel m(make(4749,ken,false),immune?make(2766,{17418,17419,17420,17421,17422},true,200,6000):foe());
        m.play(4,pass);all(m,1,immune?0:-1,"1122");
        check("1122 免弱转害怕",immune,m.status(1,6));
    }
    for(bool setup:{false,true}){
        Duel m(make(4749,ken,false),foe(200,6000,0,{10004,20010,20050,14022,10037}));
        if(setup)m.play(pass,2);
        m.play(4,1);check("1922 断后封属",setup?-1:1,m.level(1,0));
        m.play(pass,1);check("1922 到期",setup?1:3,m.level(1,0));
    }
    int drop=0;
    for(int i=1;i<=200;++i){
        Duel m(make(4749,{10447,10445,29026,37882,37883},false),foe(),i);
        m.play(0,pass);drop+=m.level(1,3)==-1;
        int hp=m.hp(1);m.play(1,pass);check("10445 红伤",1,m.hp(1)<hp);
    }
    std::cerr<<"10447 降特防 "<<drop<<"/200\n";check("5 15%两支",1,drop>=10&&drop<=55);
    return done();
}
