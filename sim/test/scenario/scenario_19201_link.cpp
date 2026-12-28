// effect_icon 1806、effect_des 243/244。只用正式换人与伤害消耗链接，不读层数。
#include "add05_match.h"
using namespace add05;
namespace {
Team ours(){
    auto a=build(4600,2197,{37093,28587,28586,37090,37094});
    a.hp=4170;
    a.skills[0].pp=2;
    auto v=lineup(make_pet(9,"超能",{20017,10004,10630,22240,11668},180,110,9000));
    v[0].elementalAttributes[0]=10;
    v[1]=a;
    v[2].elementalAttributes[0]=12;
    v[2].hp=1234;
    for(auto& sk:v[2].skills)sk.pp=1;
    return v;
}
ElfPet light(){
    return make_pet(3,"光攻",{10635,20017,14022,20027,10004},500,150,9000);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    auto base=ours();
    base[1]=rival();

    base[0].elementalAttributes[0]=12;

    for(int n:{0,1,2,3,4}){
        Match normal(base,lineup(light()));
        auto bare=ours();bare[1]=rival();Match exposed(bare,lineup(light()));
        Match m(ours(),lineup(light()));
        for(int i=0;i<n;i++){
            int before=m.hp(0);
            int x=normal.hp(0),y=exposed.hp(0);
            normal.play(kPass,0);exposed.play(kPass,0);
            x-=normal.hp(0);y-=exposed.hp(0);
            m.play(kPass,0);
            int loss=before-m.hp(0);
            std::cerr<<"光打超能 第"<<i+1<<"次掉血 "<<loss<<std::endl;
            check("借场下光系抗性三次，第四次恢复克制",x>0&&y>x&&loss==(i<3?x:y));
        }
        m.play(11,kPass);
        m.play(12,kPass);
        eq(2197,false,"上限",n==0?6000:30000,m.front(0)["maxHp"]);
        eq(2197,false,"体力",n<=1?4170:1234,m.hp(0));
        eq(2197,false,"PP",n<=2?2:1,pp(m,0,0));
        m.play(11,kPass);m.play(12,kPass);
        eq(2197,false,"重复同步不耗级",n<=2?2:1,pp(m,0,0));
    }
    Match lightOnly(base,lineup(light()));
    lightOnly.play(kPass,0);
    const int small=9000-lightOnly.hp(0);
    for(int n:{0,1,2,3}){
        auto a=ours();a[1].hp=1;
        Match m(a,lineup(light()));
        for(int i=0;i<n;i++)m.play(kPass,0);
        m.play(11,0);
        check("本体被击败",m.hp(0)==0);
        m.play(12,-1);
        int health[]={2134,1834,1534,1234};
        eq(2197,false,"按剩余链接回复",health[n],m.hp(0));
        for(int j=0;j<5;++j)eq(2197,false,"五招分别回复",4-n,pp(m,0,j));
        m.play(10,kPass);
        int hp=m.hp(0);m.play(kPass,0);
        check("清链接后不再借用抗性",hp-m.hp(0)>2*small);
    }
    {
        auto a=ours();a[2].hp=1;
        std::swap(a[2],a[0]);
        Match m(a,lineup(light()));
        m.play(kPass,0);check("队友被击败",m.hp(0)==0);
        m.play(12,-1);
        int hp=m.hp(0);m.play(kPass,0);
        check("已倒下队友不再提供抗性",hp-m.hp(0)>2*small);
    }
    return finish();
}
