#pragma once
#include "swarm66B.h"
namespace s76 {
using namespace b66;
// 参考 seer-fight-lab/docs/research/battle-mechanism-findings.md:68，百级、无本系、1 倍克制、无暴击。
// 只用原文威力和开局面板列出许可的 39 个整数结果。每一局都检查，并要求实际打出两个端点。
struct Bounds {
    int power, top, bottom, lowSeed=0, highSeed=0;
    Bounds(int p,int atk,int def=100):power(p),top(84*p*atk/(100*def)+2),bottom(top*217/255){}
    void see(int seed,int red) {
        bool allowed=false;
        for(int r=217;r<=255;++r)allowed|=red==top*r/255;
        if(!allowed)std::cerr<<"OUT seed="<<seed<<" power="<<power<<" want="<<bottom<<".."<<top<<" got="<<red<<std::endl;
        REQUIRE(allowed);
        if(!lowSeed && red==bottom)lowSeed=seed;
        if(!highSeed && red==top)highSeed=seed;
    }
    bool done()const{return lowSeed && highSeed;}
    void report(const char* label)const{
        std::cerr<<"RANGE "<<label<<" power="<<power<<" min="<<bottom<<" seed="<<lowSeed
                 <<" max="<<top<<" seed="<<highSeed<<std::endl;
        REQUIRE(done());
    }
};
inline int strike(Match& m,int slot,int reply=kPass){
    int hp=m.hp(1);
    m.play(slot,reply);
    return hp-m.hp(1);
}
}
