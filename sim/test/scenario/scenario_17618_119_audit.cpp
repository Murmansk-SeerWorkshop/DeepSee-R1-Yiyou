// 只在真实击败时回血。技能 36745 效果 2056，破团体副位/祝福/复活不能当击败。
// 结算后己方体力的变化才作为判据。3586 会按自身半血反伤。
// 每次都打在首发，4950 首发钺，避免御反真干扰。
#include "pets_a_actions.h"
using namespace pets_a;
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 for(int s:{0,1})for(int id:{12,4950,3586,3311,3739}){
    int up=0,down=0;
    for(int i=1;i<=(id==3739?16:1);++i){
        auto a=make_pet(3724,"混沌·哈肯萨",{36744,28381,28380,32587,36745},550,6500,30000);a.hp=10000;
        auto b=make_pet(12,"波克尔",{10033,10001,10008,20017,10037},150,1500,1000);
        if(id==4950)b=make_pet(id,"帝皇之戎",{38567,29467,29466,38566,38568},200,1200,1046,official_mark(id,2552));
        if(id==3586)b=make_pet(id,"战之狂热·英卡洛斯",{38119,26057,26056,31894,31897},200,1200,1207,official_mark(id,1171));
        if(id==3311)b=make_pet(id,"圣光灵神",{38634,38633,29507,29506,38635},200,1200,883,official_mark(id,922));
        if(id==3739)b=make_pet(id,"玛洛迪斯",{29211,32664,26425,32662,32665},200,1200,1100,official_mark(id,1315));
        Match m(s?b:a,s?a:b,1000003*i);
        m.play(s?-2:4,s?4:-2);
        bool alive=m.hp(1-s)>0;
        up+=alive;down+=!alive;
        result(id,s,alive?"0":"1",std::to_string(int(m.hp(s)==30000)));
    }
    std::cerr<<"SUMMARY id="<<id<<" seat="<<s<<" survive="<<up<<" ko="<<down<<"\n";
 }
 REQUIRE(failures==0);
}
