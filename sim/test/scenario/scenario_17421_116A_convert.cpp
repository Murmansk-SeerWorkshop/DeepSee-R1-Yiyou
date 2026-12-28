// 《时点一览》264–266，官方2206。穿盔不能穿伤转体，首次转化当轮触发后再登场还能转化。
// 星光·排山倒海有699、1568，没有独立伤害。拿掉转化后不能靠破盾解释掉血。
#include "duel_116A.h"
using namespace timing116;
int main() {
    if(!PetFactory::initialize_runtime_data())return 2;
    for(int s:{0,1}) {
        Game g(s,side({p12,p3763}),side({p4648}));
        g.turn(swapTo(1),3);
        check(g.pet().at("id")==3763 && g.hp()==g.full() && g.pp(1,3)==4,s,
              "中切乌瑞娅接星光·排山倒海，穿盔不穿伤转体",{g.hp(),g.full(),g.pp(1,3)});
        Game first(s,side({p3763}),side({p4648}));
        first.turn(skip,3);
        check(first.hp()==first.full() && first.pp(1,3)==4,s,
              "首发乌瑞娅接同一穿盔招，首次应转体",{first.hp(),first.full(),first.pp(1,3)});
        Game ordinary(s,side({p3763}),side({p12}));
        ordinary.turn(skip,0);
        int hp=ordinary.hp();
        ordinary.turn(skip,0);
        check(hp==ordinary.full() && ordinary.hp()<hp,s,"普通攻击只转首次",{hp,ordinary.hp()});
    }
    return failed?1:0;
}
