 
 
#include "common.h"
#include "limited_skill.h"

namespace {

 
 
EffectResult effect_1937_switch_shield(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1937, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1937, args,
                     "1937 布局=[owner,target,盾点]");
    const int owner = args.int_args[0];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1937, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0, 1937, args, "需要 盾点 > 0");
    limited_skill::on_active_switch(ctx, owner, 1937, [owner, points](BattleContext* c) {
        c->getPet(owner).shield_bank_.add(0, points, 1937, 0);
    });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1937, effect_1937_switch_shield)
