 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kActionSelectSkill = 1;    

 
 
EffectResult effect_78_physical_miss_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];    
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[opp][0] != kActionSelectSkill) {
        return EffectResult::kOk;    
    }
    const int slot = ctx->roundChoice[opp][1];
    const auto& skills = ctx->getPet(opp).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return EffectResult::kOk;
    }
    if (skills[static_cast<std::size_t>(slot)].type == SkillType::Physical) {
        ctx->ws.hit_rate_mod[opp] = 0.0f;    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_78_physical_miss_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 78, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 78, args,
                     "78 布局=[owner,target,回合数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 78,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 78, args, "需要 回合数 > 0");
     
     
    (void)effect_78_physical_miss_tick(ctx, args);
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 78, rounds,
                          {owner, opp}, &effect_78_physical_miss_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_432_all_miss_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod[opp] = 0.0f;    
    return EffectResult::kOk;
}

 
 
EffectResult effect_432_all_miss_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 432, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 432, args,
                     "432 布局=[owner,target,回合数]（int_count>=3）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 432,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 432, args, "需要 回合数 > 0");
    (void)effect_432_all_miss_tick(ctx, args);    
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 432, rounds,
                          {owner, opp}, &effect_432_all_miss_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(78, effect_78_physical_miss_window);
SKILL_EFFECT(432, effect_432_all_miss_window);
