 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int kStatMap[6] = {0, 2, 1, 3, 4, 5};

}   

 
 
EffectResult effect_622_self_boost_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 622, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 622, args,
                     "622 布局=[owner,target,六槽×6,chance]");
    const int self = args.int_args[0];
    const int chance = args.int_args[8];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 622, args, "owner 越界");
    EFFECT_ARG_GUARD(chance > 0, 622, args, "需要 chance>0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
     
    for (int i = 0; i < 6; ++i) {
        const int delta = args.int_args[2 + i];
        if (delta != 0) {
            (void)g_core->stat_change(ctx, self, kStatMap[i], delta);
        }
    }
     
    if (roll_skill_percent(*ctx, 622, 0, self, self, chance)) {
        for (int i = 0; i < 6; ++i) {
             
            const int lv = args.int_args[2 + i];
            if (lv > 0) {
                (void)g_core->stat_change(ctx, self, kStatMap[i], lv);
            }
        }
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(622, effect_622_self_boost_double)
