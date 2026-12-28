// 实测：未消除不补，消除后异常未生效才补。
// 对手前置钢筋铁骨，限伤后的害怕只在破天闪这一击触发。
// 未断到不减伤以两侧互换方式测，锁定第2轮与第3轮的第一击。
#include "add01_match.h"
using namespace add01;
namespace {
int hit(int side,int gap,bool off){
    BattlePetMessage q;q.pet_id=4717;q.chosen_skills_id={37749,10404,37751,28942,37752};
    q.numerical_base={150,150,200,200,500,6000};q.disabled_effects.soul_marks={2306};
    if(off)q.disabled_effects.skill_effects={2034};
    auto p=PetFactory::create_pet(q),enemy=make_pet(2,"对照",{10304,20017,10004,20027,24515},100,300,60000);
    Match m(side?enemy:p,side?p:enemy,10145);m.play(side?pass:2,side?2:pass);
    for(int n=1;n<gap;n++)m.play(pass,pass);
    m.play(side?0:pass,side?pass:0);return 6000-m.hp(side);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int side:{0,1})for(int wait:{1,2}){
        int on=hit(side,wait,false),off=hit(side,wait,true);
        std::cerr<<"MITIGATE side="<<side<<" wait="<<wait<<" on="<<on<<" off="<<off<<"\n";
        check("2034 ratio",1,off>0 && on==off);
    }
    for(bool limited:{false,true}){
        auto p=host(4766,{37909,29045,29046,37910,37911},6000,500,800);
        Duel m(p,false,make_pet(2,"钢筋铁骨",{21148,10004,20017,20050,20027},100,100,60000));
        m.turn(pass,limited?0:pass);m.turn(4);
        check("2300 fear",limited,m.status(1,6));
        if(limited)check("2300 actual cap",49720,m.hp(1));
    }
    return done();
}
