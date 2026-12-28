// 原训练配置与实战槽序不同。用正式刷法文件作输入，验证旧顺序的实战后果。
#include "add05_match.h"
#include <fstream>
using namespace add05;
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    nlohmann::json cfg;
    std::ifstream("builds-92.json")>>cfg;
    auto preset=[&](int id,int soul){
        for(auto& p:cfg.at("pets"))if(p.at("id")==id)
            return build(id,soul,p.at("variants")[0].at("skills").get<std::array<int,5>>(),400);
        throw std::runtime_error("训练刷法缺失");
    };
    auto a=lineup(preset(4600,2197));a[1]=preset(4503,2108);
    auto b=rival(200,100,10000);b.shield_bank_.add(0,5000,7,0);
    Match m(a,lineup(b));m.play(11,kPass);
    std::array<int,5> expect{5,5,5,20,5};
    for(int i=0;i<5;i++)eq(2197,false,"旧槽序同步",expect[i],pp(m,0,i));
    m.play(0,kPass);
    eq(1737,false,"残戮67点缺口及八段消强",7590,m.hp(1));
    check("行动结束时全回后自然扣1",pp(m,0,0)==5&&pp(m,0,1)==30&&pp(m,0,2)==30&&pp(m,0,3)==35&&pp(m,0,4)==6);
    // 区别真零与空位。实际第五技能为零时，玄武不能转而扣非零的第一格。
    auto x=build(4995,2553,{38548,29463,29464,38549,38550},500);
    a[1].soulMark=SoulMark{};
    a[1].skills[0].pp=3;a[1].skills[4].pp=0;
    Match q(lineup(x),a);q.play(1,11);
    check("玄武不跳过用尽的第五技能",pp(q,1,0)==3&&pp(q,1,4)==0);
    auto user=build(4600,2197,{28586,28587,37090,37093,37094},500);
    auto other=make_pet(2,"对手",{28300,28858,20017,10004,10630},100,100,30000);
    Match r(user,other);r.play(kPass,0);
    // 28300 的 843 使下两轮先制+2，须等窗口结束才轮到大数先手。
    r.play(kPass,kPass);r.play(kPass,kPass);
    REQUIRE(level_sum(r,1)>0);
    r.play(0,1);REQUIRE(r.first()==0);
    check("2109免一次并消强",!r.status(0,1)&&level_sum(r,1)==0);
    r.play(kPass,1);check("2109第二次中毒",r.status(0,1));
    return finish();
}
