#pragma once
#include "pets_a_actions.h"
#include <primitives/battle_primitives.h>

// 库贝萨篇 16–26、208，实测（234）。伤害分栏读战报，不能用整轮净掉血判倍率。
// 无抗性、无护罩的目标只应收到一笔主体伤害，其后恰好一笔按已损体力计的 20–40% 粉伤。
namespace fix53 {
struct KubesaReport {
    int main=0,pink=0;
    KubesaReport(pets_a::Match& m,DamageKind kind,int missing){
        int step=0;
        for(auto& fr:m.ctx().tape_.samples())for(auto& e:fr.events){
            if(e.type!=EventType::EVENT_TAKE_DAMAGE||e.target!=1)continue;
            std::cerr<<"1317 event "<<e.damage_kind<<" "<<e.amount<<std::endl;
            if(step==0){REQUIRE(e.damage_kind==int(kind));main=e.amount;}
            else {REQUIRE(step==1&&e.damage_kind==int(DamageKind::PERCENT_VALUE));pink=e.amount;}
            ++step;
        }
        REQUIRE(step==2);
        bool legal=false;
        for(int pct=20;pct<=40;++pct)if((missing+main)*pct/100==pink)legal=true;
        REQUIRE(legal);
    }
};
}
