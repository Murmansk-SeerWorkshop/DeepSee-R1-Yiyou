// 实测：未消除不补，消除后异常未生效才补。
// 梅赫维特 4853。seer-fight-lab《梅赫维特》S1 曝绑在场、阵亡未消逝仍挂曝；S2-1 切入当回合结束后才得唱词；
// S2-2 遇曝回满不限主动切换；S4-1、M3-2 两种减伤相加；S4-3 四句各看自己的条件再一起触发、叙事诗按句数减先制；
// M1-4、M5-4 绑自身回合类；M3-4 转化不看免疫。
#include "add04_pairs.h"
#include "add09_trace.h"
using namespace add04;
namespace {
using add09::Trace; using add09::pp;
constexpr Bar kBar{29215,29216,38171,38172,38173};
ElfPet mei(std::vector<std::pair<int,int>> swap={},int speed=500,int hp=9000){
    auto p=hero(4853,kBar,0,9000,speed,250);
    for(auto [slot,id]:swap)p.skills[slot]=Skills(id);
    p.hp=hp;return sure(p);
}
// 对手：0 拍打 1 高速移动，其余按需换；攻击 atk，不暴击。
ElfPet rival(std::vector<std::pair<int,int>> swap={},int speed=200,int atk=150,int hp=60000){
    auto p=plain(2,speed,atk,hp);
    for(auto [slot,id]:swap)p.skills[slot]=Skills(id);
    for(auto& s:p.skills)s.critical_strike_rate=0;
    return sure(p);
}
Team side(ElfPet lead,ElfPet other){Team t=make_party(other);t[0]=std::move(lead);return t;}
bool vanished(Trace& m){return m.events(1,EventType::EVENT_VANISH)>0;}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    {   // 朝曦：切入当回合自动出灼目天星，欢歌要到回合结束后才到手，这回合不回 PP。
        Trace m(side(rival(),mei()),side(rival(),rival()));
        const int full=mei().skills[0].pp;
        m.turn(11,kPass);
        eq(2456,false,"切入当回合用掉 1 点，不回",full-1,pp(m,0));
        m.turn(kPass,kPass);
        eq(2456,true,"下一回合欢歌回 1 点",full,pp(m,0));
    }
    {   // 朝曦遇曝：前一只阵亡后补位，对手有曝，照样回满。对手 2 固伤100 3 红炎冲击波（50% 烧伤，触发永沐）。
        Trace m(side(rival({},500,150,250),mei({},500,1000)),side(rival({{2,11522},{3,19531}},200,1),rival()));
        m.turn(kPass,3);
        while(m.hp(0)>0)m.turn(kPass,2);
        m.turn(11,-1);
        eq(2456,false,"阵亡补位遇曝回满体力",9000,m.hp(0));
    }
    // 永沐：梅赫维特阵亡但未消逝仍挂曝；曝随对手换下清掉。0 梅在后备 1 梅先阵亡 2 对手挂曝后换下再上。
    for(int mode:{0,1,2}){
        auto killer=rival({},500,30000);
        auto lead=mode==1?mei({},500,50):killer;
        Trace m(side(lead,mode==1?killer:mei()),side(rival({{2,11522},{3,19531}},200,1,3000),rival()));
        if(mode==1){m.turn(kPass,2);REQUIRE(m.hp(0)==0);m.turn(11,-1);}
        m.turn(kPass,3);
        if(mode==2){m.turn(kPass,11);m.turn(kPass,10);}
        m.turn(0,kPass);REQUIRE(m.hp(1)==0);
        eq(307,mode>0,mode==0?"后备梅赫维特：带曝被击败即消逝":mode==1?"阵亡的梅赫维特仍挂曝":"换下再上，曝已清",mode!=2,vanished(m));
    }
    {   // 只有摇篮曲：受击、体力低都不是它的时点，不回血。
        Trace m(mei(),rival());
        m.turn(3,kPass);m.turn(kPass,1);
        const int hp=m.hp(0);m.turn(kPass,0);
        eq(309,false,"只持摇篮曲，受击和回合末都不回血",true,m.hp(0)<hp);
    }
    {   // 赞颂＋欢歌：战斗阶段结束时体力低于对手，欢歌的条件成立，赞颂一起触发。
        Trace m(mei(),rival());
        m.turn(2,kPass);m.turn(0,kPass);
        const int lv=m.level(0,0);m.turn(kPass,kPass);
        eq(309,true,"欢歌成立时赞颂也触发，全属性+1",lv+1,m.level(0,0));
    }
    // 叙事诗两句先制-2：梅 0 级招＋843 的 2 级，对手光闪击 3 级且更快；减 1 打平对手先，减 2 梅先。
    for(int copies:{1,2}){
        Trace m(mei({{0,10004}},50),rival({{2,10630}},1000));
        m.turn(kPass,1);
        for(int i=0;i<copies;i++)m.turn(1,kPass);
        m.turn(kPass,0);m.turn(0,2);
        eq(2374,copies==2,copies==1?"一句只减 1，对手先手":"两句减 2，梅赫维特先手",copies==1,m.first());
    }
    {   // 无可断时只有三句唱词 45%。首击是没有减伤的基准。
        Trace m(mei(),rival({},200,1500));
        m.turn(kPass,0);const int bare=m.damage(0,DamageKind::NORMAL);
        for(int i=0;i<3;i++)m.turn(3,kPass);
        m.turn(2,0);const int cut=m.damage(0,DamageKind::NORMAL);
        std::cerr<<"bare="<<bare<<" cut="<<cut<<"\n";
        REQUIRE(bare>0&&cut>0);
        eq(2034,false,"只有唱词 45%，保留 55% 及两轮浮动",true,cut*100>=bare*46&&cut*100<=bare*66);
    }
    {   // 2384：对手有曝和烧伤，随后开下 2 次免疫异常；烧伤仍转成焚烬，后手的高速移动出不来。
        bool tried=false;
        for(int seed=1;seed<=40&&!tried;seed++){
            Trace m(mei({{0,19531}}),rival({{2,28334},{3,19531}},200,1),seed*1000003);
            m.turn(kPass,3);
            m.turn(0,2);
            if(!m.status(1,2)||m.status(0))continue;
            tried=true;
            m.turn(2,1);
            eq(2384,false,"有免疫次数时烧伤仍转成焚烬，对手动不了",0,m.level(1,4));
        }
        REQUIRE(tried);
    }
    {   // 1311 绑梅赫维特：对手换人后用属性招仍全属性-1（攻击那一项）。
        Trace m(side(mei(),rival()),side(rival(),rival()));
        m.turn(0,kPass);m.turn(kPass,11);m.turn(kPass,1);
        eq(1311,true,"换上来的对手用属性招也-1",-1,m.level(1,0));
    }
    {   // 1372 绑梅赫维特：对手换人后用攻击招仍焚烬。
        Trace m(side(mei(),rival()),side(rival(),rival()));
        m.turn(4,kPass);m.turn(kPass,11);m.turn(kPass,0);
        eq(1372,false,"换上来的对手用攻击招也焚烬",true,m.status(1,22));
    }
    {   // 1372 只看攻击招：对手开神秘守护不算未触发，守护还在，永佑恒阳附不上失明。
        Trace m(mei({{0,29232}}),rival({{2,20050}}));
        m.turn(4,kPass);m.turn(kPass,2);m.turn(0,kPass);
        eq(1372,true,"对手用属性招不断它的回合类",false,m.status(1,20));
    }
    {   // 余晖：梅赫维特阵亡时对手有曝，补位的那只登场后 1 回合内免疫并反弹。
        Trace m(side(mei({},500,150),rival()),side(rival({{0,29232},{2,11522},{3,19531}},200,1),rival()));
        m.turn(kPass,3);
        while(m.hp(0)>0)m.turn(kPass,2);
        m.turn(11,-1);m.turn(kPass,0);
        eq(2456,true,"余晖给补位者免疫并反弹",true,!m.status(0,20)&&m.status(1,20));
    }
    return finish();
}
