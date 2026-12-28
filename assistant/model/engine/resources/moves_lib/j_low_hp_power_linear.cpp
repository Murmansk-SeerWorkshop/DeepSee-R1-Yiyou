 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
EffectResult effect_100_low_hp_power_linear(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 100, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 100, args,
                     "100 布局=[owner,target]（0 参效果）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 100, args, "owner 越界");
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(owner).skills.size())) {
        return EffectResult::kOk;
    }
    const int base = ctx->getPet(owner).skills[static_cast<std::size_t>(idx)].power;
    const int max_hp = max_hp_of(ctx, owner);
    const int lost = max_hp - ctx->getPet(owner).hp;
     
    if (base == 0 && max_hp > 0 && lost > 0) {
        ctx->ws.skill_power_view[owner] += lost * 100 / max_hp;
        return EffectResult::kOk;
    }
    if (base <= 0 || lost <= 0 || max_hp <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.skill_power_view[owner] += base * lost / max_hp;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(100, effect_100_low_hp_power_linear)
