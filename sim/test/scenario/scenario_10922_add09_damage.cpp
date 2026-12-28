// 实测：未消除不补，消除后异常未生效才补。
// 1892 开窗后用属性技，低于半血双倍；护罩挡住照回，且不算免疫、不补真伤。697 白皑无视 250 限伤。
// 2501 幻世领域判无效，260、520 特攻重新结算。886、1304 取同一攻击在到期前后作比。
#include "add09_trace.h"
using namespace add09;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int id:{38421,29216})for(bool hood:{false,true}){
        auto p=host(id==38421?4000:4853,id==38421?2513:2456,id,50);
        p.hp=500;
        auto f=plain();if(hood)f.hood_bank_.add(0,2000,2495,0);
        Trace m(p,f);
        m.turn(0,1);
        int hp=m.hp(0);
        m.turn(1,kPass);
        check(m.hp(0)==hp+600,"1892 low recovery");
        check(m.damage(1,DamageKind::TRUE_DMG)==0,"1892 hood is not immunity");
    }
    for(bool bypass:{false,true}){
        auto p=host(4000,2513,29371);
        if(!bypass)without(p,0,697);
        auto f=plain(2,200,520);f.skills[3]=Skills(21783);
        Trace m(p,sure(f));
        m.turn(kPass,3);
        m.turn(kPass,0);
        m.turn(0,kPass);
        check((m.damage(1,DamageKind::ATTRIBUTE)>250)==bypass,"697 limit bypass");
    }
    for(int atk:{260,520}){
        int red[2];
        for(int k:{0,1}){
            auto p=make_pet(4000,"薇尔诗",{38421,20017,10004,20027,14022},50,atk,3000,official_mark(4000,2513));
            if(!k)without(p,0,2501);
            auto f=plain();f.skills[3]=Skills(28527);
            Trace m(p,sure(f));
            m.turn(kPass,3);m.turn(0,kPass);
            check(m.events(1,EventType::EVENT_SKILL_INVALID)>0,"2501 invalid");
            red[k]=m.damage(1,DamageKind::NORMAL);
        }
        check(red[0]==0 && red[1]>0,"2501 recalculation after invalid");
    }
    for(int id:{27497,29188,38173}){
        int red[2][3];
        for(int k:{0,1}){
            auto p=host(id==38173?4853:4186,id==38173?2456:2447,id,50);
            if(!k)without(p,0,id==38173?1304:886);
            Trace m(p,plain());m.turn(0,1);
            for(int i=0;i<3;i++){
                m.turn(2,kPass);
                red[k][i]=m.damage(1,DamageKind::NORMAL);
            }
        }
        for(int i=0;i<3;i++)
            check((red[1][i]>red[0][i])==(i<(id==38173?2:1)),id==38173?"1304 two turns":"886 next only");
    }
    int unbroken=0;
    for(bool window:{false,true}){
        auto f=plain();f.skills[3]=Skills(28469);
        Trace m(host(4000,2513,38420),f);
        m.turn(kPass,window?3:kPass);
        m.turn(0,kPass);
        if(!window)unbroken=m.damage(1,DamageKind::NORMAL);
        check(m.events(1,EventType::EVENT_BREAK)==int(window) && m.status(1,5)==window && (m.damage(1,DamageKind::NORMAL)>unbroken)==window,"2498 burn frost break gate");
    }
    return finish();
}
