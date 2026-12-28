#pragma once
// 阵容取自 实际配招和培养，17402/17404 沿用原件。
// 各场均从建队开始，不预埋战斗状态。读取双方客户端可见的体力、PP、等级、印记和异常。
#include "duel_68C.h"
namespace b116 {
using group68c::Json;
struct Step { int a, b; };
using Steps=std::vector<Step>;
constexpr int replaceSlot = -99;
struct Panel {
    Json value;
    int hp() const {return value.at("pet").at("hp");}
    int max() const {return value.at("pet").at("maxHp");}
    int id() const {return value.at("pet").at("id");}
    Json levels() const {return value.at("pet").at("levels");}
    int pp(int move) const {
        for(auto& x:value.at("pet").at("skills")) if(x.at("id")==move)return x.at("pp");
        throw std::runtime_error("面板无此招");
    }
    int status(int k) const {
        for(auto& a:value.at("abnormalStates"))if(a.at("id")==k)return a.at("remaining");
        return 0;
    }
    bool mark(int k) const {
        for(auto& a:value.at("marks"))if(a.at("id")==k&&a.at("count")>0)return true;
        return false;
    }
};
struct Round { Panel a,b; };
using Game=std::vector<Round>;
inline Game play(int side, unsigned seed, const std::string& left,const std::string& right, const Steps& steps) {
    std::array<fix42::Side,2> t;
    t[side].party=left;t[1-side].party=right;
    LocalBattleControl c;
    const auto id=fix42::open(c,t,seed);
    Game g;
    auto record=[&](){
        auto b=Json::parse(c.inspect(id).value().state_json);
        g.push_back({{b.at(side?"player1":"player0")},{b.at(side?"player0":"player1")}});
        std::cout<<" "<<g.back().a.hp()<<"/"<<g.back().b.hp();
    };
    record();
    for(auto [a,b]:steps){
        for(int k=0;k<(b==replaceSlot?1:2);++k){
            auto v=c.inspect(id).value();
            const int who=v.next_player;
            if(who<0)throw std::runtime_error("提前终局");
            const int m=who==side||b==replaceSlot?a:b;
            using A=BattleCloneAction;
            A op=A::Skip;
            int slot=0;
            if(m<0){op=A::ChoosePet;slot=-m-1;}
            if(m>0){
                op=A::SelectSkill;slot=-1;
                auto skills=Json::parse(v.state_json).at(who?"player1":"player0").at("pet").at("skills");
                for(int i=0;i<5;++i)if(skills.at(i).at("id")==m)slot=i;
                if(slot<0)throw std::runtime_error("选招不在场");
            }
            auto r=c.submit(id,who,op,slot);
            if(!r.primary)throw std::runtime_error(r.primary.error);
        }
        record();
    }
    auto& z=g.back();
    std::cout<<" 末级"<<z.a.levels()<<"/"<<z.b.levels()
             <<" 异常"<<z.a.value.at("abnormalStates")<<"/"<<z.b.value.at("abnormalStates");
    return g;
}
struct Suite {
    int failures=0, count=0;
    template<class F> void both(const char* rule,unsigned seed,const std::string& a,const std::string& b,
                                  const Steps& steps,F check){
        for(int side:{0,1}){
            ++count;
            std::cout<<rule<<" 方="<<side<<" 种="<<seed;
            bool ok=false;
            try{
                auto g=play(side,seed,a,b,steps);
                ok=check(g);
            }catch(const std::exception& e){std::cout<<" "<<e.what();}
            std::cout<<(ok?" OK":" FAIL")<<std::endl;
            failures+=!ok;
        }
    }
    int result() const {
        std::cout<<"双向合计="<<count<<" 失败="<<failures<<std::endl;
        return failures||!count;
    }
};
}
