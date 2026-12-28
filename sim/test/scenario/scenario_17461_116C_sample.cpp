// 《术语一览·六①》/《术语一览·六②》。连击区间和首次连击基数来自官方 side_effect_arg，
// 1863 在自然扣 PP 前读取。强化/弱化、重复使用、换人都由双方真行动产生。
#include "duel_116C.h"
using namespace c116;
int main(){
 if(!PetFactory::initialize_runtime_data())return 2;
 for(int s:{0,1}){
    for(auto [p,m,lo,hi]:std::vector<std::array<int,4>>{
        {4648,37381,5,10},{4275,35375,5,10},{3986,33889,3,8},{4184,38461,8,16},
        {4361,35826,5,5},{4422,36147,7,7},{4697,37685,5,5},{3886,37809,90,90}}){
        check(s,("连击 "+std::to_string(m)).c_str(),[&]{
            Range hits;std::set<int> boost,ordinary;int bonus=0;
            for(int seed=1;seed<=160;++seed){
                auto g=play(s,seed,{p},{3056},{{m,0}});
                auto& x=g.back();
                if(x.red<=0)continue;
                hits.add(x.hits);
                if(p==4648){
                    if(x.level(0)>0&&x.level(0)==x.level(4)&&x.level(0)==x.level(5))boost.insert(x.red);
                    if(!x.level(0))ordinary.insert(x.red);
                }
                if(p==4275&&x.foe>0&&g[0].foe-x.foe>x.red)++bonus;
            }
            hits.show();
            if(p==4648){
                int common=0;for(int n:boost)common+=ordinary.count(n);
                std::cout<<" 攻速命同升/未升红伤交集="<<common;
                if(!common)return false;
            }
            if(p==4275){std::cout<<" 有附伤="<<bonus;if(!bonus)return false;}
            return hits.min()==lo&&hits.max()==hi;
        });
    }
    check(s,"539 先消强后仍享选招时翻倍",[&]{
        Range a,b;int wiped=0;
        for(int seed=1;seed<=32;++seed)for(bool up:{false,true}){
            auto g=play(s,seed,{4147},{12},{{0,up?20017:0},{37963,0}});
            if(g.size()!=3||!g[2].red)continue;
            if(up&&g[1].level(4,true)>0&&!g[2].level(4,true)){b.add(g[2].red);++wiped;}
            if(!up)a.add(g[2].red);
        }
        a.show();b.show();std::cout<<" 已消="<<wiped;
        return a.min()>0&&b.min()>a.min()&&wiped>0;
    });
    check(s,"1443 首用、连用、断开",[&]{
        Range first,next,reset;
        for(int seed=1;seed<=48;++seed){
            auto g=play(s,seed,{3797},{3056,4648},{{32954,0},{32954,0}});
            if(g.size()==3&&g[1].red&&g[2].red){first.add(g[1].red);next.add(g[2].red);}
            auto h=play(s,seed,{3797},{4648,3056},{{32954,0},{32956,0},{32954,-1}});
            if(h.size()==4&&h[1].red)reset.add(h[3].red);
        }
        first.show();next.show();reset.show();
        return first.min()>0&&next.min()>first.min()&&reset.min()>0&&reset.min()<next.min();
    });
    check(s,"2237 双方末只和对手多一只",[&]{
        Range tie,extra;
        for(int seed=1;seed<=32;++seed){
            tie.add(play(s,seed,{4706},{3056},{{28886,0}}).back().red);
            extra.add(play(s,seed,{4706},{3056,12},{{28886,0}}).back().red);
        }
        tie.show();extra.show();
        return tie.min()>0&&extra.min()>tie.min();
    });
    check(s,"2289 无雷辰、点亮雷辰",[&]{
        Range dark,lit;
        for(int seed=1;seed<=24;++seed){
            dark.add(play(s,seed,{4765},{3056},{{37908,0}}).back().red);
            auto g=play(s,seed,{4765},{4648,3056},{{29043,0},{37908,-1}});
            if(g.size()==3)lit.add(g[2].red);
        }
        dark.show();lit.show();
        return dark.min()==100&&lit.min()>dark.max();
    });
    check(s,"2108 未击败后下次攻击无视坚硬",[&]{
        Range base,later;
        for(int seed=1;seed<=36;++seed){
            auto a=play(s,seed,{4599},{4648,3022},{{0,0},{37087,-1}});
            auto b=play(s,seed,{4599},{4648,3022},{{37088,0},{37087,-1}});
            if(b.size()!=3||!b[1].foe||!b[1].red)continue;
            base.add(a[2].red);later.add(b[2].red);
        }
        base.show();later.show();
        return base.min()>0&&later.min()>base.min();
    });
    check(s,"2203 起手与累积回合",[&]{
        Range first,later;
        for(int seed=1;seed<=32;++seed){
            first.add(play(s,seed,{4605},{3056},{{37132,0}}).back().red);
            later.add(play(s,seed,{4605},{3056},{{0,0},{0,0},{0,0},{37132,0}}).back().red);
        }
        first.show();later.show();
        return first.min()>0&&later.min()>first.min();
    });
 }
 return failures?1:0;
}
