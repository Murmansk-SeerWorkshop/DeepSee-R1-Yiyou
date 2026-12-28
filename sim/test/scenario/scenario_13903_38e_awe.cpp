// 1188「{0}回合内自身受到攻击则使对手{1}，未触发则吸取对手最大体力的 1/{2}」，逐回合结算。
// 实测窗口内对方用属性技，无受攻补吸。未命中按 conditional-triggered.mjs 的 attackMiss。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
// 格劳瑞 4004 的 27066：3 回合，麻痹（id 0），1/3。对手上限 60000，每次吸 20000。
ElfPet king(){
    BattlePetMessage a;a.pet_id=4004;a.oracle_on=true;a.numerical_base={200,200,100,100,500,9000};
    a.chosen_skills_id={27066,33992,27067,29412,38473};
    return PetFactory::create_pet(a);
}
ElfPet foe(bool miss=false){
    auto p=plain(2,200,1);
    if(miss){p.skills[0].must_hit=0;p.skills[0].accuracy=0;}
    return p;
}
// 第一回合施放时对手空过，不吸；第二回合对手做一件事。
void second(const std::string& what,int act,bool miss,int want){
    Match m(team(king(),plain(3)),team(foe(miss),plain(3)));
    m.play(0,kPass);
    eq(1188,false,"施放当回合没受攻击，不吸",60000,m.hp(1));
    m.play(kPass,act);
    eq(1188,false,what,want,m.hp(1));
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    second("对手用属性技，不吸",1,false,60000);
    second("对手切换，不吸新上场的",11,false,60000);
    second("对手攻击未命中，吸一次",0,true,40000);
    {
        Match m(team(king(),plain(3)),team(foe(),plain(3)));
        m.play(0,0);                 // 570 免疫这一下攻击
        m.ctx().seerRobot[1].elfPets[0].hp=60000;
        m.play(kPass,0);
        eq(1188,false,"受到攻击，对手麻痹",1,m.status(1,0));
        eq(1188,false,"麻痹上了就不吸",60000,m.hp(1));
        for(int i=0;i<3;++i)m.play(kPass,kPass);
        const int left=m.hp(1);
        m.play(kPass,kPass);
        eq(1188,false,"3 回合过后不再吸",left,m.hp(1));
    }
    return finish();
}
