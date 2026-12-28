 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1486ChanceBase = 991486100;    
constexpr int k1486OutcomeBase = 991486200;   

void set_storage_int(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
EffectResult effect_1486_shield_chance_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1486, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1486, args,
                     "1486 布局=[owner,target,pct]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1486,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (pct <= 0) {
        set_storage_int(ctx, k1486ChanceBase + owner, 0);
        set_storage_int(ctx, k1486OutcomeBase + owner, 0);
        return EffectResult::kOk;
    }
    int chance = pct;
    if (ctx->getPet(owner).shield_bank_.total() > 0) {
        chance = std::min(100, pct * 2);    
    }
    set_storage_int(ctx, k1486ChanceBase + owner, chance);
    const bool doubled = roll_skill_percent(*ctx, 1486, 0, owner, opp, chance);
    set_storage_int(ctx, k1486OutcomeBase + owner, doubled ? 1 : 0);
    if (doubled) {
        amp_extra(ctx, owner, 100);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1486, effect_1486_shield_chance_double)
