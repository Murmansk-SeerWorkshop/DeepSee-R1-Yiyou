 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

EffectResult effect_1934_offfield_dead_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1934, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1934, args,
                     "1934 布局=[owner,target,每只死亡增伤%]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int per_dead = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target == 1 - owner, 1934, args,
                     "需要 owner/target 为对向双方");
    EFFECT_ARG_GUARD(per_dead >= 0
                         && per_dead <= (std::numeric_limits<int>::max() - 100) / 5,
                     1934, args, "需要非负步长且最多五只的增伤可安全表示");
    if (!executed_skill_is_attack(ctx, owner) || !g_core || !g_core->count_dead) {
        return EffectResult::kOk;
    }
    const int dead = g_core->count_dead(ctx, owner, DeadScope::OFF_FIELD);
    const int bonus = dead * per_dead;
    return effect_set_damage_amp(ctx, EffectArgs(std::vector<int>{owner, target, bonus}));
}

}   

SKILL_EFFECT(1934, effect_1934_offfield_dead_amp)
