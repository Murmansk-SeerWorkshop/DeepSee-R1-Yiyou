// 实测：未消除不补，消除后异常未生效才补。
// 191、1932 直到到期后一轮。灼目天星以神秘守护免焚烬，令属性技使用者下降到第三次。
// 2034 未消除不减伤，比较同种子摘除；1880 吸强后一回合。1443 六击和断连。
#include "add09_trace.h"
using namespace add09;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(int id:{27496,29188}){
        int n=id==27496?4:5;
        auto f=plain();f.skills[3]=Skills(29232);
        for(int i=0;i<=n;i++){
            Trace m(host(4186,2447,id,50),sure(f));m.turn(0,1);
            for(int j=0;j<i;j++)m.turn(kPass,kPass);
            m.turn(kPass,3);
            check(m.status(0,20)==(i==n),"191/1932 expiry");
            if(!i)check(m.status(1,20),"191/1932 reflect");
        }
    }
    {
        auto f=plain();f.skills[3]=Skills(20050);
        Trace m(host(4853,2456,29215,50),sure(f));m.turn(0,3);
        for(int i=1;i<=4;i++){
            m.turn(kPass,1);
            check(m.level(1,0)==-std::min(i,3),"1311 duration");
        }
    }
    for(int id:{38171,38423}){
        int red[2][3];
        for(int k:{0,1}){
            auto p=host(id==38171?4853:4000,id==38171?2456:2513,id,50);
            if(!k)without(p,0,id==38171?2034:1880);
            auto f=plain(2,700,500);f.skills[3]=Skills(10630);Trace m(p,sure(f));
            m.turn(0,id==38171?3:1);
            for(int i=0;i<3;i++){
                if(id==38171)m.turn(kPass,0);else m.turn(2,kPass);
                red[k][i]=m.damage(id==38171?0:1,DamageKind::NORMAL);
            }
        }
        for(int i=0;i<3;i++){
            if(id==38171)check(red[1][i]==red[0][i],"2034 no window, no mitigation");
            else check((red[1][i]>red[0][i])==(i==0),"1880 one round amp");
        }
    }
    int hit[2][7];
    for(int k:{0,1}){
        auto p=host(4186,2447,34899);if(!k)without(p,0,1443);
        Trace m(sure(p),plain());
        for(int i=0;i<7;i++){
            if(i==6)m.turn(1,kPass);
            m.turn(0,kPass);hit[k][i]=m.damage(1,DamageKind::NORMAL);
        }
    }
    for(int i=0;i<7;i++)check((hit[1][i]>hit[0][i]*11/10)==(i>0 && i<6),"1443 reset");
    check(hit[1][5]<hit[0][5]*21/10 && hit[1][5]>hit[0][5]*18/10,"1443 cap");
    return finish();
}
