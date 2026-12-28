 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j143_undefeat_pink_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || owner == target || denom <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& opp_pet = ctx->getPet(target);
    if (opp_pet.hp <= 0) {
        return EffectResult::kOk;    
    }
    const int pink = max_hp_of(ctx, target) / denom;
    if (pink > 0) {
         
        (void)g_core->deal_pink_damage(ctx, target, pink, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1173_undefeat_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1173, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1173, args,
                     "1173 布局=[owner,target,denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1173, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1173, args, "需要 denom > 0");
    (void)register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_1, owner, 1173,  1,
                                std::vector<int>{owner, target, denom},
                                &j143_undefeat_pink_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_172_second_damage_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 172, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 172, args,
                     "172 布局=[owner,target,denom]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     172, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 172, args, "需要 denom > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
     
     
     
    const bool cast_second = acted_second(ctx, owner);
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, denom, cast_second](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->heal_amount) {
                return;
            }
            if (!cast_second) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;
            }
            (void)g_core->heal_amount(c, owner, d.final / denom);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_689_high_damage_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 689, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 689, args,
                     "689 布局=[owner,target,阈值,分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     689, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && denom > 0, 689, args, "需要 阈值/分母 > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, denom](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;
            }
            if (d.final <= threshold) {
                return;    
            }
            (void)heal_max_hp_fraction(c, owner, denom);
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1173, effect_1173_undefeat_pink)
SKILL_EFFECT(172, effect_172_second_damage_heal)
SKILL_EFFECT(689, effect_689_high_damage_heal)
