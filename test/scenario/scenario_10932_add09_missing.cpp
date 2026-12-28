// 实测：未消除不补，消除后异常未生效才补。
// 沙海无可消除则不翻倍；有隔位活队友时对方登场次免挡掉第一种。
// 2096 免疫攻击是技能无效，附带弱化也不能落地。对照本来没有焚烬免疫的一方。
#include "add09_trace.h"
using namespace add09;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(bool window:{false,true}){
        int red[2];
        for(int k:{0,1}){
            auto p=host(4000,2513,38420);if(!k)without(p,0,2498);
            auto f=plain();f.skills[3]=Skills(28469);
            Trace m(p,sure(f));m.turn(kPass,window?3:kPass);m.turn(0,kPass);
            red[k]=m.damage(1,DamageKind::NORMAL);
        }
        std::cerr<<"2498 window="<<window<<" off="<<red[0]<<" on="<<red[1]<<std::endl;
        check(window?red[1]>red[0] && red[1]<3*red[0]:red[1]==red[0],"2498 each untriggered doubles");
    }
    // 去掉我方隔位精灵，不再给对方次免。对方隔位阵亡时两种都被挡。
    for(bool permanent:{false,true}){
        auto a=lineup(host(4000,2513,38420));
        // 隔位按未消逝的阵容数（Fight Lab 薇尔诗 S2–S10），所以只留两只。
        for(int i=2;i<6;i++)a[i]=PetFactory::create_empty_pet();
        auto b=lineup(host(4000,2513,28469));
        if(permanent)b[2].hp=0;
        else for(int i=2;i<6;i++)b[i]=PetFactory::create_empty_pet();
        Trace m(a,b);m.turn(kPass,0);m.turn(0,kPass);
        check(m.events(1,EventType::EVENT_BREAK)>0,"2498 successful purge");
        check(m.status(1,2)!=permanent && m.status(1,5)!=permanent,"2498 both or neither");
    }
    {
        auto f=plain();f.skills[3]=Skills(20050);
        Trace m(host(4853,2456,29215),sure(f));m.turn(kPass,3);
        m.turn(0,4);
        check(m.events(0,EventType::EVENT_SKILL_INVALID)>0 && m.level(0,2)==0,"2096 invalidates attack rider");
        m.turn(kPass,4);
        check(m.events(0,EventType::EVENT_SKILL_INVALID)>0 && m.level(0,2)==0,"2096 second attack invalid");
        m.turn(kPass,4);
        check(m.level(0,2)==-1,"2096 rider after expiry");
    }
    for(int id:{38171,38420}){
        for(bool boost:{false,true}){
            auto f=plain();f.skills[3]=Skills(20012);
            Trace m(host(id==38171?4853:4000,id==38171?2456:2513,id),sure(f));
            // 沙海入场时双方各获一次次免，移除隔位队友来单独观察 1347。
            if(id==38420){
                auto a=lineup(host(4000,2513,id));a[2]=PetFactory::create_empty_pet();
                Trace clean(a,lineup(sure(f)));
                clean.turn(kPass,boost?1:kPass);clean.turn(0,kPass);
                check(clean.level(1)==(boost?-2:0) && clean.status(1,8)==boost,"1347 anomaly only reversed");
                continue;
            }
            m.turn(kPass,boost?1:kPass);m.turn(0,kPass);
            check(m.level(1)==(boost?-2:0) && m.status(1,id==38171?2:8)==boost,"1347 anomaly only reversed");
        }
    }
    return finish();
}
