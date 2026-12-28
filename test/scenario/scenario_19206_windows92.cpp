// 191/81/693/1065/1909/1892 窗口的相邻回合。取技能面板和实际掉血。
#include "add05_match.h"
using namespace add05;
namespace {
constexpr int P=kPass;
ElfPet actor(int id,int move){
    return make_pet(id,id==4600?"斯布林蒂":"库坦",{move,10004,20017,28586,37094},500,125,6000);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(auto move:{28299,28587}){
        for(int wait:{3,4}){
            auto b=make_pet(2,"对手",{28858,10004,20017,14022,10008},150,100,30000);
            Match m(actor(move==28299?4503:4600,move),b);
            m.play(0,P);
            for(int i=1;i<wait;i++)m.play(P,P);
            m.play(P,0);
            check("191第4轮反弹、第5轮不反弹 "+std::to_string(move),m.status(1,1)==(wait==3)&&m.status(0,1)==(wait==4));
        }
    }
    {
        auto a=actor(4600,28587);
        // 压低面板命中，区分「必中」与普通命中。
        a.skills[1].accuracy=1;
        Match m(a,rival(150,100,30000),923321);
        m.play(0,P);
        for(int i=0;i<3;++i){
            int before=m.hp(1);m.play(1,P);
            std::cerr<<"81 观察含300吸取="<<before-m.hp(1)<<std::endl;
            check("81下两回合必中及窗外",i<2?before-m.hp(1)>300:before-m.hp(1)==300);
        }
    }
    {
        int observed[2][3]{};
        for(bool off:{false,true}){
            auto a=actor(4503,28299);
            if(off){
                auto mon=official_data::OfficialDataStore::instance().repository().load_monster(4503);
                DisabledEffects skip;skip.skill_effects={693};a.skills[0]=Skills(28299,*mon,{},skip);
            }
            auto b=rival(100,50,30000);
            b.shield_bank_.add(0,5000,7,0);
            Match m(a,b);m.play(0,P);
            for(int n=0;n<3;n++){
                int sh=m.front(1)["shield"];m.play(1,P);
                observed[off][n]=sh-m.front(1)["shield"].get<int>();
                std::cerr<<"693 摘除="<<off<<" 次="<<n+1<<" 盾损="<<observed[off][n]<<std::endl;
            }
        }
        for(int n=0;n<3;n++)check("693下两轮加倍再过期",observed[1][n]>0&&observed[0][n]==observed[1][n]*(n<2?2:1));
    }
    for(int hp:{2999,3000,3001}){
        auto a=actor(4600,28587);a.hp=hp;
        Match m(a,rival(150,1500,30000));m.play(3,0);
        check("1909严格过半再重置",(m.hp(0)==6000)==(hp>3000));
    }
    for(int wait:{3,4}){
        auto a=actor(4503,28300);a.hp=2000;
        Match m(a,rival(150,100,30000));m.play(0,P);
        for(int i=1;i<wait;i++)m.play(P,P);
        m.play(2,P);
        eq(1065,false,"第4轮触发，第5轮失效",wait==3?6000:4000,m.hp(0));
    }
    for(bool dispel:{false,true}){
        auto b=make_pet(2,"断回合",{37090,28858,20017,10004,10630},150,100,30000);
        Match m(actor(4600,28587),b);m.play(0,P);
        m.play(P,dispel?0:P);m.play(P,1);
        check("191断后不反",m.status(0,1)==dispel&&m.status(1,1)!=dispel);
    }
    return finish();
}
