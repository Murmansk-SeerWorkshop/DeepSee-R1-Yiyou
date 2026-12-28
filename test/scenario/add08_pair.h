#pragma once
// 收尾规矩：同种子、同技能栏，实验组正常，另一组仅禁当前招式的一条效果。
// 概率试验每档 200 局，以双方提交后的面板差判定，记录次数和正反例种子。
#include <primitives/battle_primitives.h>
#include "add08_match.h"
#include <sstream>
using namespace add08;
namespace {
ElfPet actor(int id,int move,int off,int speed=500){
    int sm=id==3886?2341:id==4633?2238:1317;
    auto p=pet(id,sm,{move,10004,20017,10630,20027},speed,160,30000);
    auto raw=official_data::OfficialDataStore::instance().repository().load_monster(id);
    REQUIRE(raw);
    DisabledEffects mask;
    if(off)mask.skill_effects.push_back(off);
    p.skills[0]=Skills(move,*raw,{},mask);
    return p;
}
ElfPet target(){return make_pet(2,"受方",{10004,20017,20027,10630,37526},200,130,60000);}
struct Pair {
    Match on,off;
    Pair(int p,int move,int effect,int seed=807313,int speed=500):
        on(actor(p,move,0,speed),target(),seed),off(actor(p,move,effect,speed),target(),seed){
        std::cerr<<"PAIR pet="<<p<<" move="<<move<<" remove="<<effect<<" seed="<<seed<<std::endl;
    }
    void both(auto fn){fn(on);fn(off);}
    void play(int a=0,int b=kPass){both([=](Match& m){m.play(a,b);});}
};
void ail(Match& m,int s,int id){
    apply_anomaly(&m.ctx(),s,id,6,1-s,-1,ChanceSource::Skill);
    REQUIRE(m.status(s,id));
}
void trial(int p,int move,int effect,bool boost=false){
    int yes=0,no=0,firstYes=-1,firstNo=-1;
    for(int i=1;i<=200;++i){
        int seed=i*1791397;
        std::ostringstream scratch;
        auto* coutbuf=std::cout.rdbuf(scratch.rdbuf());
        auto* cerrbuf=std::cerr.rdbuf(scratch.rdbuf());
        Pair q(p,move,effect,seed);
        q.both([&](Match& m){
            if(boost)m.ctx().ability_levels[0][2]=1;
            if(effect==39)m.ctx().getPet(1).skills[1].pp=3;
        });
        q.play(0,effect==39?1:kPass);
        std::cout.rdbuf(coutbuf);std::cerr.rdbuf(cerrbuf);
        bool hit=false;
        if(effect==39){
            hit=pp(q.on,1,0)<pp(q.off,1,0);
            if(hit)check(39,"扣三PP且高速不能行动",pp(q.on,1,0)==pp(q.off,1,0)-3&&q.on.level(1)==0&&q.off.level(1)==2);
        }
        if(effect==1129)hit=60000-q.on.hp(1)>2*(60000-q.off.hp(1));
        if(effect==1482)hit=q.on.status(1,15)&&!q.off.status(1,15);
        if(effect==1364){
            for(int id:{15,22,27})hit|=q.on.status(1,id);
            REQUIRE(!q.off.status(1));
        }
        if(hit){if(yes++==0){firstYes=seed;std::cout<<scratch.str();}}
        else if(no++==0){firstNo=seed;std::cout<<scratch.str();}
    }
    std::cerr<<"TRIAL effect="<<effect<<" boost="<<boost<<" yes="<<yes<<" no="<<no<<" seeds="<<firstYes<<"/"<<firstNo<<std::endl;
    check(effect,"两支都有",yes>0&&no>0&&yes+no==200);
}
}
