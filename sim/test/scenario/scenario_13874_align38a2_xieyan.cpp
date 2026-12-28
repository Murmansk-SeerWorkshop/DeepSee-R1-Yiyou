// 1378「全属性+{0}，{1}%翻倍，未触发则{2}回合内每回合…」。seer-fight-lab《圣谕邪魇(绊)》
// M3-2、实测：没翻倍时施放当回合就是第 1 次，当轮 [2,1,1,1,2,2]，下一轮 [3,1,1,1,3,3]。
// 参考 M3-2 和 4554-28442-镜-0-56：双方施放当轮均提升，首轮计入总次数。
#include "add05_match.h"
using namespace add05;
namespace {
using Six=std::array<int,6>;
Six levels(Match& m){Six v{};for(int i=0;i<6;i++)v[i]=m.level(0,i);return v;}
std::string text(const Six& v){std::string s;for(int x:v)s+=std::to_string(x)+",";return s;}
void same(const std::string& label,Match& m,const Six& want){
    std::cerr<<"LV "<<label<<" want="<<text(want)<<" got="<<text(levels(m))<<"\n";
    check(label,levels(m)==want);
}
}
int main(){
    REQUIRE(PetFactory::initialize_runtime_data());
    const std::array<int,5> bar{36851,28441,28442,36856,36857};
    bool single=false,doubled=false,again=false;
    for(int seed=1;seed<=16||(!again&&seed<=80);seed++){
        Match m(build(4554,2148,bar,500),rival(),seed);
        m.play(2,kPass);
        if(m.level(0,1)==2){doubled=true;same("翻倍只有全+2",m,{2,2,2,2,2,2});continue;}
        single=true;
        same("先手当轮就补第1次",m,{2,1,1,1,2,2});
        if(seed%2){
            m.play(kPass,kPass);same("第2次",m,{3,1,1,1,3,3});
            m.play(kPass,kPass);same("第3次",m,{4,1,1,1,4,4});
            m.play(kPass,kPass);same("三次后停",m,{4,1,1,1,4,4});
        }else{
            m.play(2,kPass);
            if(m.level(0,1)==2){again=true;same("窗口里再放一次，这一轮只补一次",m,{4,2,2,2,4,4});}
        }
    }
    check("两支都出现",single&&doubled&&again);
    bool late=false;
    for(int seed=1;seed<=8&&!late;seed++){
        Match m(build(4554,2148,bar,100),rival(),seed);
        m.play(2,1);if(m.level(0,1)==2)continue;
        late=true;
        same("后手当轮补第1次",m,{2,1,1,1,2,2});
        for(int k=3;k<=4;k++){m.play(kPass,kPass);same("后手第"+std::to_string(k-1)+"次",m,{k,1,1,1,k,k});}
        m.play(kPass,kPass);same("后手三次后停",m,{4,1,1,1,4,4});
        m.play(kPass,kPass);same("后手第五轮不再增加",m,{4,1,1,1,4,4});
    }
    check("后手单倍出现",late);
    bool other=false;   // 酣胆素心 [1,30,2,1,0,0,0,1,0]
    for(int seed=1;seed<=8&&!other;seed++){
        Match m(make_pet(2,"受测",{28910,20017,10004,20027,14022},500,100,6000),rival(),seed);
        m.play(0,kPass);if(m.level(0,1)==2)continue;
        other=true;
        same("28910 当轮",m,{2,1,1,1,2,1});
        m.play(kPass,kPass);same("28910 第2次",m,{3,1,1,1,3,1});
        m.play(kPass,kPass);same("28910 两次后停",m,{3,1,1,1,3,1});
    }
    check("28910 单倍出现",other);
    return finish();
}
