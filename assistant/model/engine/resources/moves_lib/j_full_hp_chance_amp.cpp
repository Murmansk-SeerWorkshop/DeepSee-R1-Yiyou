 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1525ChanceBase = 991525100;    
constexpr int k1525OutcomeBase = 991525200;   

void set_storage_int(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
EffectResult effect_1525_full_hp_chance_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1525, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1525, args,
                     "1525 布局=[owner,target,chance,boost]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance_arg = args.int_args[2];
    const int boost = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 1525,
                     args, "需要 owner/target ∈ {0,1}");
     
    if (chance_arg <= 0 || boost <= 0) {
        set_storage_int(ctx, k1525ChanceBase + owner, 0);
        set_storage_int(ctx, k1525OutcomeBase + owner, 0);
        return EffectResult::kOk;
    }
    int chance = chance_arg;
    if (ctx->getPet(owner).hp == max_hp_of(ctx, owner)) {
        chance = std::min(100, chance_arg * 2);    
    }
    set_storage_int(ctx, k1525ChanceBase + owner, chance);
    const bool landed = roll_skill_percent(*ctx, 1525, 0, owner, opp, chance);
    set_storage_int(ctx, k1525OutcomeBase + owner, landed ? 1 : 0);
    if (landed) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(boost);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1525, effect_1525_full_hp_chance_amp)
