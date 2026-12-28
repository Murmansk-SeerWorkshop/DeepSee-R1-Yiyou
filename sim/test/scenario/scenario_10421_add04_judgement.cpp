// 2532/546/547/2552/2553，先用第五，未击败后第一次属性技追伤，第二次不追伤。
// 通过待命快照配置进入场景，在正式提交前校验待命 id 的精灵王身份。
#include "mistike_wuxiang_19.h"
using namespace souls19;
namespace {
ElfPet king(int hp=9000){
 BattlePetMessage p;p.pet_id=4004;p.oracle_on=true;p.chosen_skills_id={38471,29412,38472,27066,38473};
 p.numerical_base={200,200,100,100,500,hp};return PetFactory::create_pet(p);
}
}
int main(){
 REQUIRE(PetFactory::initialize_runtime_data());
 {Match m(king(),plain());m.play(4,kPass);int h=m.hp(1);m.play(3,kPass);
  eq(2552,false,"第一次属性追伤",1,m.hp(1)<h);h=m.hp(1);m.play(3,kPass);
  // 实测窗口内对方用属性技，无受攻补吸。
  eq(2552,false,"第二次不追伤，未受攻击不吸取",h,m.hp(1));}
 for(int n:{3,4,5}){
    auto p=king();
    BattlePetMessage w;w.pet_id=2739;w.chosen_skills_id={17298,24017,24016,24015,17299};
    w.numerical_base={200,200,100,100,200,9000};
    // 出战队伍以已登记的精灵王作后备，待命名单从官方库挑选。
    auto spare=PetFactory::create_pet(w);spare.hp=100;spare.skills[0].pp=0;
    auto own=lineup(p);own[1]=spare;
    Match m(own,lineup(plain()));
    int filled=0;
    for(int id:{2787,2844,2880,2881,2882}){
        if(!PetFactory::pet_is_spirit_king(id))continue;
        m.ctx().standby_pet_ids[0][filled]=id;m.ctx().standby_is_spirit_king[0][filled++]=true;
        if(filled==n)break;
    }
    REQUIRE(filled==n);
    m.ctx().standby_initialized=true;
    m.play(2,kPass);
    eq(2553,false,"待命阈值",n==5?1:0,m.hp(0));
    if(n==5){m.play(2,1);eq(2553,false,"再次发动不重复消耗",1,m.hp(0));}
    m.play(11,n==5?kPass:-1);
    eq(2553,false,"后备王恢复",9000,m.hp(0));
    auto f=m.front(0);eq(2553,false,"后备王恢复PP",f.at("skills")[0].at("maxPp"),f.at("skills")[0].at("pp"));
 }
 return finish();
}
