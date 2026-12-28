// 实测：未消除不补，消除后异常未生效才补。
// 茉蕊儿篇 M1-3。英卡洛斯魂印免异常。战之狂热提供可断回合，
// 断成但感染被免时吸血。空过对照无回合可断，不补。
#include "add01_match.h"
using namespace add01;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(bool buff:{false,true}){
        auto p=host(3613,{37194,37193,28646,26131,37195},6000);
        p.hp=5000;
        Duel m(p,false,host(3586,{38119,26057,26056,31894,31897},9000,100));
        m.turn(pass,buff?2:pass);
        int before=m.hp(0);
        m.turn(4);
        check("对手免感染",0,m.status(1,27));
        check("仅断成且感染未落地才吸取",buff,m.hp(0)>before);
    }
    return done();
}
