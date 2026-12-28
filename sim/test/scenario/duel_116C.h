// 阵容取 常用阵容 的实际变体。只读正常战报和玩家面板。
// 行动写技能号，0 放弃，负数是换入的队员下标。每个比较在两个席位各自重新开局。
#pragma once
#include "fix42_lab.h"
#include <nlohmann/json.hpp>
#include <sstream>
#include <set>
namespace c116 {
using J=nlohmann::json;
const J builds=J::parse(R"teams({"3932":{"petId":3932,"oracle":true,"trustBar":false,"traitId":1349,"skills":[29093,33652,26900,33648,33653],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"12":{"petId":12,"oracle":false,"trustBar":false,"traitId":2144,"skills":[10008,20016,20017,10039,10036],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":18,"ev":[255,0,0,0,255,0],"inscriptions":[42716,42716,42716],"titleId":471}},
"3022":{"petId":3022,"oracle":false,"trustBar":false,"traitId":1349,"skills":[24717,24707,19248,19227,19230],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3056":{"petId":3056,"oracle":false,"trustBar":false,"traitId":2144,"skills":[19368,24780,24779,19366,19369],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3940":{"petId":3940,"oracle":true,"trustBar":false,"traitId":2144,"skills":[33691,29135,26920,33693,33694],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[40512,40512,40512],"titleId":471}},
"4147":{"petId":4147,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37963,34698,27396,27395,38437],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40513,40513,40513],"titleId":471}},
"4875":{"petId":4875,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38283,29276,29275,38282,38284],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4648":{"petId":4648,"oracle":false,"trustBar":false,"traitId":2144,"skills":[37383,28738,10020,37387,37381],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}},
"4000":{"petId":4000,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38422,38421,29371,38420,38423],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40517,40517,40517],"titleId":471}},
"4450":{"petId":4450,"oracle":true,"trustBar":false,"traitId":2146,"skills":[36301,28167,28166,36295,36303],"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"4661":{"petId":4661,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37459,28781,28780,37458,37460],"cultivate":{"ev":[252,0,4,0,0,252],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4605":{"petId":4605,"oracle":false,"trustBar":false,"traitId":2146,"skills":[37135,28611,28610,37132,37136],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4633":{"petId":4633,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37304,28701,28700,37300,28702],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4912":{"petId":4912,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38425,29373,29372,38424,38426],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[40513,40513,40513],"titleId":471}},
"4258":{"petId":4258,"oracle":true,"trustBar":false,"traitId":2146,"skills":[35287,27681,27680,35189,38515],"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"4946":{"petId":4946,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38537,29456,29455,38536,38538],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"4541":{"petId":4541,"oracle":false,"trustBar":false,"traitId":2146,"skills":[36790,28407,28406,36786,36791],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4797":{"petId":4797,"oracle":false,"trustBar":false,"traitId":2152,"skills":[38019,29108,29107,38018,38020],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3797":{"petId":3797,"oracle":true,"trustBar":false,"traitId":2144,"skills":[29446,32956,26568,32954,37337],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"4599":{"petId":4599,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37083,28583,28584,37087,37088],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":8,"ev":[0,0,128,128,0,254],"inscriptions":[42644,42644,42644],"titleId":471}},
"4706":{"petId":4706,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37835,37834,28989,28885,28886],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4765":{"petId":4765,"oracle":false,"trustBar":false,"traitId":2144,"skills":[37906,29043,29044,37907,37908],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}},
"4275":{"petId":4275,"oracle":false,"trustBar":false,"traitId":1349,"skills":[35377,27724,27723,35375,35378],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3896":{"petId":3896,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37872,33462,26810,26809,33463],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3986":{"petId":3986,"oracle":false,"trustBar":false,"traitId":1349,"skills":[33893,27021,27020,33889,33894],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4184":{"petId":4184,"oracle":true,"trustBar":false,"traitId":2144,"skills":[38461,29019,34894,27494,34895],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"4361":{"petId":4361,"oracle":false,"trustBar":false,"traitId":1349,"skills":[35830,27942,27941,35826,35831],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4422":{"petId":4422,"oracle":false,"trustBar":false,"traitId":2144,"skills":[36141,28090,28091,36146,36147],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}},
"4697":{"petId":4697,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37684,28907,28906,37683,37685],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3886":{"petId":3886,"oracle":true,"trustBar":false,"traitId":1349,"skills":[37810,37809,28973,26781,37811],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3291":{"petId":3291,"oracle":false,"trustBar":false,"traitId":1349,"skills":[30380,25295,25294,30376,30381],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"3311":{"petId":3311,"oracle":true,"trustBar":false,"traitId":1349,"skills":[38634,38633,29507,29506,38635],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3983":{"petId":3983,"oracle":true,"trustBar":false,"traitId":1349,"skills":[29193,33902,27025,33898,37964],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4620":{"petId":4620,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37210,28654,28653,37209,37211],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4816":{"petId":4816,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38084,29148,29147,38083,38085],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4865":{"petId":4865,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38245,29252,29251,38244,38246],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4358":{"petId":4358,"oracle":true,"trustBar":false,"traitId":2146,"skills":[35813,27934,27933,35809,38358],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"2987":{"petId":2987,"oracle":false,"trustBar":false,"traitId":1349,"skills":[19102,24640,24638,19100,19103],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4677":{"petId":4677,"oracle":false,"trustBar":false,"traitId":1349,"skills":[37515,37514,37513,37512,28810],"cultivate":{"ev":[0,0,128,127,0,255],"natureId":11,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4421":{"petId":4421,"oracle":false,"trustBar":false,"traitId":2144,"skills":[36127,36130,28088,36131,36132],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}},
"4866":{"petId":4866,"oracle":false,"trustBar":false,"traitId":1349,"skills":[38251,29256,29255,38250,38252],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":12,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4808":{"petId":4808,"oracle":false,"trustBar":false,"traitId":2144,"skills":[38054,29128,29127,38053,38055],"cultivate":{"ev":[255,0,0,0,0,255],"natureId":1,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"3577":{"petId":3577,"oracle":false,"trustBar":false,"traitId":2144,"skills":[31846,26032,26031,31844,31847],"cultivate":{"ev":[255,0,0,0,255,0],"natureId":18,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}},
"4717":{"petId":4717,"oracle":false,"trustBar":false,"traitId":2146,"skills":[28942,37751,28941,37749,37752],"cultivate":{"ev":[0,255,0,0,0,255],"natureId":8,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4945":{"petId":4945,"oracle":false,"trustBar":false,"traitId":2144,"skills":[38533,29453,29454,38534,38535],"cultivate":{"hpCap20":true,"guild":true,"annual":true,"natureId":1,"ev":[255,0,0,0,0,255],"inscriptions":[42644,42644,42644],"titleId":471}},
"3724":{"petId":3724,"oracle":true,"trustBar":false,"traitId":1349,"skills":[36744,28381,28380,32587,36745],"cultivate":{"ev":[0,0,128,128,0,254],"natureId":5,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42644,42644,42644],"titleId":471}},
"4853":{"petId":4853,"oracle":false,"trustBar":false,"traitId":2146,"skills":[38172,29216,29215,38171,38173],"cultivate":{"ev":[0,255,0,0,255,0],"natureId":16,"hpCap20":true,"guild":true,"annual":true,"inscriptions":[42716,42716,42716],"titleId":471}}}
)teams");
struct Team {
    std::vector<int> lineup;
    bool dawn=false;
    J reserve;
    Team(std::initializer_list<int> ids):lineup(ids){}
    fix42::Side load() const {
        J party=J::array();
        for(int i:lineup)party.push_back(builds.at(std::to_string(i)));
        if(!reserve.is_null())party.push_back(reserve);
        fix42::Side cfg{J{{"party",party}}.dump(),{}};
        if(dawn)cfg.parts={1301035,1301036,1301037,1301038};
        return cfg;
    }
};
struct Capture {
    std::ostringstream out;
    std::streambuf* prev=std::cout.rdbuf(out.rdbuf());
    ~Capture(){std::cout.rdbuf(prev);}
};
struct Result {
    int red=0,hits=0,me=0,foe=0;
    J a,b;
    bool status(int id,bool other=false)const{
        for(auto& x:(other?b:a).at("abnormalStates"))if(x.at("id")==id)return true;
        return false;
    }
    int level(int i,bool other=false)const{return (other?b:a).at("pet").at("levels").at(i);}
};
using Moves=std::vector<std::array<int,2>>;
using Game=std::vector<Result>;
inline Game play(int side,int seed,Team a,Team b,Moves moves){
    Capture logs;
    LocalBattleControl c;
    std::array<fix42::Side,2> cfg{a.load(),b.load()};
    if(side)std::swap(cfg[0],cfg[1]);
    auto opened=c.start({fix42::robot(cfg[0]),fix42::robot(cfg[1])},seed,50,true,true);
    if(!opened)throw std::runtime_error(opened.error);
    auto id=opened.id;
    auto panel=[&](int who){return J::parse(c.inspect(id)->state_json).at(who?"player1":"player0");};
    Game game;
    for(size_t n=0;;++n){
        Result r;
        r.a=panel(side);r.b=panel(1-side);
        r.me=r.a.at("pet").at("hp");r.foe=r.b.at("pet").at("hp");
        std::istringstream lines(logs.out.str());
        for(std::string line;std::getline(lines,line);){
            std::string mark="造成红伤=";
            auto pos=line.find(mark);
            if(pos==std::string::npos||line.find(std::to_string(side)+"号机器人")>line.find(" 使用"))continue;
            auto tail=line.substr(pos+mark.size());
            r.red=std::stoi(tail);
            auto h=tail.find("（");
            r.hits=h==std::string::npos?1:std::stoi(tail.substr(h+std::string("（").size()));
        }
        game.push_back(r);
        if(n==moves.size()||c.inspect(id)->terminal)break;
        logs.out.str("");logs.out.clear();
        for(int k=0;k<2;++k){
            int who=c.inspect(id)->next_player;
            int m=moves[n][who!=side],idx=0;
            using A=BattleCloneAction;
            auto op=m<0?A::ChoosePet:m?A::SelectSkill:A::Skip;
            if(m<0)idx=-m;
            if(m==300018)op=A::UseMedicine; // 库存首项为高级活力药
            else if(m>0){
                auto bar=panel(who).at("pet").at("skills");
                while(idx<int(bar.size())&&bar.at(idx).at("id")!=m)++idx;
                if(idx==int(bar.size()))throw std::runtime_error("没有此技能 "+std::to_string(m));
            }
            auto action=c.submit(id,who,op,idx);
            if(!action.primary)throw std::runtime_error(std::to_string(m)+" "+action.primary.error);
        }
    }
    return game;
}
int failures=0;
template<class F> void check(int side,const char* name,F test){
    bool ok=false;
    std::cout<<name<<" 席="<<side<<" ";
    try{ok=test();}catch(const std::exception& e){std::cout<<e.what();}
    std::cout<<(ok?" OK":" FAIL")<<std::endl;
    failures+=!ok;
}
struct Range {
    std::set<int> seen;
    void add(int n){if(n>0)seen.insert(n);}
    int min()const{return seen.empty()?0:*seen.begin();}
    int max()const{return seen.empty()?0:*seen.rbegin();}
    void show()const{std::cout<<" ["<<min()<<","<<max()<<"] 种="<<seen.size();}
};
}
