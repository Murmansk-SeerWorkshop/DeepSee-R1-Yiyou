#pragma once
#include "mistike_wuxiang_19.h"
namespace duel07 {
using namespace souls19;
inline Team solo(ElfPet p){
    auto a=make_party(PetFactory::create_empty_pet());a[0]=p;return a;
}
// A matched control uses the official skill constructor's effect exclusions.
// No changes to parameters, base power, or the subsequent battle.
inline ElfPet without(ElfPet p,int slot,int effect){
    const auto data=official_data::OfficialDataStore::instance().repository().load_monster(p.id);
    REQUIRE(data.has_value());
    DisabledEffects off;
    off.skill_effects.push_back(effect);
    auto& s=p.skills[slot];
    auto copy=Skills(s.id,*data,{},off);
    copy.critical_strike_rate=s.critical_strike_rate;
    copy.must_hit=s.must_hit;
    copy.accuracy=s.accuracy;
    s=copy;
    return p;
}
inline int pp07(Match& m,int side,int slot){return m.front(side)["skills"][slot]["pp"];}
inline bool critical(Match& m,int s=0){
    auto j=m.dump();auto i=j.find("\"critHappened\":[");REQUIRE(i!=std::string::npos);
    i=j.find('[',i)+1;if(s)i=j.find(',',i)+1;
    return j.compare(i,4,"true")==0;
}
inline int marks07(Match& m,int side,int id){
    auto a=m.front(side)["marks"];int sum=0;
    for(auto& x:a)if(x.at("id")==id)sum+=x.at("count").get<int>();
    return sum;
}
inline void ratio(int id,int base,int actual,int pct,int epsilon=1){
    std::cerr<<"PAIR "<<id<<" base="<<base<<" hit="<<actual<<" pct="<<pct<<std::endl;
    eq(id,false,"同种子倍率（允许逐步取整）",1,base>0 && std::abs(100*actual-pct*base)<=100*epsilon);
}
// Count one observation per completed sequence. For 200 trials use a 3.5-sigma
// binomial band, require both outcomes, and check 0/100% exactly.
inline void freq(int id,int pct,int n,int total=200){
    std::cerr<<"RATE "<<id<<" expected="<<pct<<"% observed="<<n<<"/"<<total<<std::endl;
    auto d=100*n-pct*total;
    eq(id,false,"概率及两分支",1,(pct==0 || pct==100)?d==0:
        n>0 && n<total && 4LL*d*d<=49LL*total*pct*(100-pct));
}
inline ElfPet hero(int id,int speed=500,int atk=120,int hp=3000){
    switch(id){
    case 4496:return sure(make_pet(id,"箫澈",{36543,28284,36544,36546,36547},speed,atk,hp,official_mark(id,2099)));
    case 3586:return sure(make_pet(id,"英卡洛斯",{31894,26057,31895,31896,38119},speed,atk,hp,official_mark(id,1171)));
    case 3491:return sure(make_pet(id,"修普诺斯",{31402,25811,29330,31404,31405},speed,atk,hp,official_mark(id,1086)));
    case 3788:return sure(make_pet(id,"混元天尊",{32907,26542,26543,32911,32912},speed,atk,hp,official_mark(id,1357)));
    case 4169:return sure(make_pet(id,"弑序神罗",{34807,27453,27454,34811,34812},speed,atk,hp,official_mark(id,1746)));
    default:throw std::invalid_argument("unknown carrier");
    }
}
}
