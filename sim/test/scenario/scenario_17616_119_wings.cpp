// 先击败队友，补位 2987 再被击败，查看补位界面中首宠能否选。旧 685 50%，866 100%。
#include "pets_a_actions.h"
using namespace pets_a;
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 for(int s:{0,1})for(int mid:{685,866}){
    int yes=0,no=0;
    for(int i=1;i<=24;++i){
        auto a=lineup(make_pet(12,"波克尔",{10033,10001,10008,20017,10037},300,240,790));
        a[1]=make_pet(2987,"重生之翼",{19102,24640,24638,19100,19103},200,250,1100,official_mark(2987,mid));
        auto b=lineup(make_pet(12,"波克尔",{10033,10001,10008,20017,10037},400,8000,30000));
        Match m(s?b:a,s?a:b,i*1000003);auto play=[&](int u,int v){m.play(s?v:u,s?u:v);};
        play(-2,0);REQUIRE(m.hp(s)==0);play(11,-1);play(-2,0);REQUIRE(m.hp(s)==0);
        auto raw=m.dump();auto k=raw.find(s?"\"player1\":{\"onStage\"":"\"player0\":{\"onStage\"");
        auto end=raw.find(s?",\"workspace\":":",\"player1\":{",k),first=raw.find('{',k);
        auto p=Json::parse(raw.substr(first,end-first)).at("party").at(0);
        REQUIRE(p["id"]==12);
        if(p["hp"]==790){play(10,-1);REQUIRE(m.hp(s)==790);++yes;}
        else{REQUIRE(p["hp"]==0);++no;}
    }
    std::cerr<<"SUMMARY mark="<<mid<<" seat="<<s<<" revived="<<yes<<" died="<<no<<"\n";
    result(mid,s,"1",std::to_string(int(mid==685?(yes&&no):yes==24)));
 }
 REQUIRE(failures==0);
}
