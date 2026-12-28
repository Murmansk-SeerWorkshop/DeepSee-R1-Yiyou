// 官库 4600 八招。固定种子镜像对照，比较面板、技能实际先后和扣血。
#include "add05_match.h"
using namespace add05;
namespace {
constexpr int P=kPass;
ElfPet host(int speed=450){
    return build(4600,2197,{37093,28587,28586,37090,37094},speed);
}
ElfPet more(){
    return make_pet(4600,"斯布林蒂",{28585,37091,37092,37090,37094},450,125,6000);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    for(bool same:{true,false}){
        auto a=more(),b=rival();
        a.elementalAttributes[0]=2;b.elementalAttributes[0]=same?2:12;
        Match m(a,b);m.play(0,P);
        int n=same?4:2;
        check("403同系翻倍",m.level(0,1)==n&&m.level(0,4)==n&&!m.status(1,2));
    }
    int burns=0;
    for(int i=0;i<200;i++){
        auto a=more(),b=rival();a.elementalAttributes[0]=2;b.elementalAttributes[0]=1;
        Match m(a,b,929000+i);m.play(0,P);burns+=m.status(1,2);
    }
    std::cerr<<"天敌烧伤次数="<<burns<<"/200"<<std::endl;
    check("464天敌四成",burns>=54&&burns<=106);
    for(int hp:{2999,3000,3001}){
        auto a=host();a.hp=hp;auto b=rival();
        b.shield_bank_.add(0,3000,7,0);
        Match m(a,b);m.play(0,P);
        check("1447严格过半睡眠",m.status(1,8)==(hp>3000));
        eq(1135,false,"低血回满",hp<3000?6000:hp,m.hp(0));
        eq(1135,false,"等量固伤",hp<3000?2999:6000,m.hp(1));
    }
    for(bool immune:{true,false}){
        auto b=rival(600);
        if(immune)b.soulMark=make_stat_drop_immunity_soul_mark();
        Match m(host(100),b);m.play(P,2);
        check("破防重击降防",m.level(0,2)==-1);
        m.play(0,1);
        check("881下降先制",m.first()==0);
        check("1192反馈或解除",m.level(1,2)==(immune?0:-1)&&m.level(0,2)==0);
    }
    {
        auto a=more(),b=rival();a.hp=600;b.hp=1500;
        b.shield_bank_.add(0,4000,7,0);
        Match m(a,b);m.play(1,3);
        check("746镜像五分之四",m.hp(0)==3000);
        for(int i=0;i<4;i++)m.play(P,P);
        m.play(P,3);check("746窗外不跟",m.hp(0)==3000&&m.hp(1)==6000);
    }
    {
        Match m(more(),rival());m.play(2,P);check("1211无可消不加盾",m.front(0)["shield"]==0);
        m.play(0,2);m.play(2,P);
        check("1211双向清升降",m.front(0)["shield"]==300&&level_sum(m,0)==0&&level_sum(m,1)==0);
    }
    {
        int losses[2][2]{};
        for(bool window:{false,true}){
            auto b=host(150);b.numericalBase[NumericalPropertyIndex::HP]=30000;b.hp=30000;
            Match m(more(),b);
            m.play(P,window?1:P);m.play(2,P);
            for(int i=0;i<2;i++){int before=m.hp(1);m.play(3,P);losses[window][i]=before-m.hp(1);}
            std::cerr<<"1850 次击及再击 "<<losses[window][0]<<" "<<losses[window][1]<<std::endl;
        }
        check("1850断回合只增下一击",losses[1][0]>losses[0][0]&&losses[1][1]==losses[0][1]);
    }
    {
        auto a=host(100);auto b=host(500);
        Match m(a,b);m.play(P,1);m.play(3,1);
        check("郁拂先三断回合消强且封属",m.first()==0&&level_sum(m,1)==0);
        m.play(P,0);check("1055下轮封攻",!m.status(0,8));
        m.play(P,1);check("781到期可强化",level_sum(m,1)>0);
    }
    {
        Match m(host(),rival());m.play(3,1);check("781未断不封",m.level(1)==2);
        int before=m.hp(0);m.play(P,0);check("1055未消不封",m.hp(0)<before);
    }
    for(int hp:{2400,3000,5400}){
        auto a=host();a.hp=hp;auto b=rival(300,100,5000);
        Match m(a,b);m.play(1,P);
        eq(885,false,"体力高时全强化翻倍",hp>5000?12:6,level_sum(m,0));
        eq(1892,false,"吸取量",hp<3000?4400:4700,m.hp(1));
        eq(1892,false,"吸取回血",hp==2400?3000:hp==3000?3300:5700,m.hp(0));
    }
    {
        auto a=host();a.hp=1500;auto b=rival();b.hood_bank_.add(0,2000,7,0);
        // 术语一 11.13 官方修复明确点名 1892。分开核免疫和吸收。
        Match immune(a,b);
        immune.ctx().grant_immunity(1,ImmunityType::PINK_DAMAGE,coverage_all());
        immune.play(1,P);check("1892免固定仍回血且补真",immune.hp(0)==2100&&immune.hp(1)==5800);
        Match m(a,b);m.play(1,P);
        check("1892罩全吸仍回血，保留1400罩",m.hp(0)==2100&&m.hp(1)==6000&&m.front(1)["cover"]==1400);
        for(int i=0;i<3;i++)m.play(P,P);
        m.play(3,P);check("1892窗过不再吸",m.hp(0)==2100);
    }
    {
        auto a=host(100);auto b=rival(600,50,30000);
        b.skills[0]=Skills(10008);
        Match m(a,b);m.play(1,0);
        for(int i=0;i<3;i++){m.play(4,0);check("619压先制仅两轮",m.first()==(i<2?0:1));}
    }
    {
        auto a=host(500);auto b=rival(300,1500,30000);a.hp=3800;
        Match m(a,b);m.play(2,0);
        check("1909高于半血回合后再重置",m.hp(0)==6000);
        check("1754破盾反300，1388护罩保留",m.hp(1)==29700&&m.front(0)["cover"]==300);
    }
    {
        auto a=host();a.hp=400;Match m(a,rival());m.play(2,P);
        check("大数双防护与即时重置",m.front(0)["shield"]==300&&m.front(0)["cover"]==300&&m.hp(0)==6000);
    }
    for(bool reflect:{false,true}){
        auto b=make_pet(2,"剧毒粉",{28858,28300,36575,36578,36579},200,100,30000);
        Match m(host(),b);m.play(reflect?1:2,0);
        check("191与2109免疫，反弹仅在遗世",!m.status(0,1)&&m.status(1,1)==reflect);
    }
    for(int missing:{0,1,2}){
        auto a=host();auto b=rival();
        for(int j=0;j<missing;j++)a.skills[j].pp=0;
        a.skills[4].pp=2;b.shield_bank_.add(0,3000,7,0);
        Match m(a,b);m.play(4,P);
        eq(1740,false,"只计非第五",missing==2?5700:missing==1?5850:6000,m.hp(1));
        check("1821未击败回五",pp(m,0,0)==5);
        if(missing==1){
            Match r(a,b);r.ctx().grant_immunity(1,ImmunityType::PINK_DAMAGE,coverage_all());
            r.play(4,P);check("1740免固另补200真伤",r.hp(1)==5800);
        }
    }
    {
        auto a=host(),b=rival();a.skills[0].pp=0;b.hp=1;
        Match m(a,b);m.play(4,P);check("1821击败不回",m.hp(1)==0&&pp(m,0,0)==0);
    }
    int dmg[2]{};
    for(bool same:{false,true}){
        auto a=lineup(host());auto b=rival();
        b.elementalAttributes[0]=13;a[1].elementalAttributes[0]=same?13:2;
        Match m(a,lineup(b));m.play(4,P);dmg[same]=6000-m.hp(1);
    }
    std::cerr<<"2110异系/同系 "<<dmg[0]<<"/"<<dmg[1]<<std::endl;
    check("2110同系三级增克制",dmg[1]>dmg[0]);
    return finish();
}
