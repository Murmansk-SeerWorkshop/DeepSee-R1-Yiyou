 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k2433BreakAudit  = 1024330001;    
constexpr int k2433RoundsAudit = 1024330002;    
constexpr int k2434ClearAudit  = 1024340001;    
constexpr int k2434RoundsAudit = 1024340002;    
constexpr int k2435DispelAudit = 1024350001;    
constexpr int k2435RoundsAudit = 1024350002;    
constexpr int k2437PierceAudit = 1024370001;    
constexpr int k2437SuccessAudit = 1024370002;   

 
 
 
EffectResult effect_2433_break_then_seal_attribute(BattleContext* ctx,
                                                   const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2433, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2433, args,
                     "2433 布局=[owner,target,封属回合数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1,
                     2433, args, "需要 owner/target ∈ {0,1}");
     
    bool success = false;
    if (g_core && g_core->break_round_effects) {
        for (const int side : {owner, 1 - owner}) {
            if (g_core->break_round_effects(ctx, side) == BreakResult::SUCCESS) {
                success = true;
            }
        }
    }
    ctx->plugin_storage[k2433BreakAudit] = success ? 1 : 0;
    ctx->plugin_storage[k2433RoundsAudit] = rounds;
    if (!success || rounds <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->seal_skill) {
         
        (void)g_core->seal_skill(ctx,  owner,  target,
                                  2433,  true,
                                  false,  0,
                                  rounds,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2434_clear_then_seal_attack(BattleContext* ctx,
                                                const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2434, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2434, args,
                     "2434 布局=[owner,target,封攻回合数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1,
                     2434, args, "需要 owner/target ∈ {0,1}");
     
    int cleared = 0;
    if (g_core && g_core->clear_stat_boosts) {
        for (const int side : {owner, 1 - owner}) {
            cleared += g_core->clear_stat_boosts_as(ctx, side, owner);
        }
    }
    ctx->plugin_storage[k2434ClearAudit] = cleared;
    ctx->plugin_storage[k2434RoundsAudit] = rounds;
    if (cleared <= 0 || rounds <= 0) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->seal_skill) {
        (void)g_core->seal_skill(ctx,  owner,  target,
                                  2434,  false,
                                  true,  0,
                                  rounds,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2435_dispel_then_immune(BattleContext* ctx,
                                            const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2435, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2435, args,
                     "2435 布局=[owner,target,免疫回合数]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2435, args, "需要 owner ∈ {0,1}");
     
    int dispelled = 0;
    if (g_core && g_core->dispel_active_anomalies) {
        for (const int side : {owner, 1 - owner}) {
            dispelled += g_core->dispel_active_anomalies(ctx, side);
        }
    }
    ctx->plugin_storage[k2435DispelAudit] = dispelled;
    ctx->plugin_storage[k2435RoundsAudit] = rounds;
    if (dispelled <= 0 || rounds <= 0) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         2435,  false,
                        EffectScope::ON_STAGE,  0,
                         2435,  ImmunityTier::Modern);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2437_pierce_then_break(BattleContext* ctx,
                                           const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2437, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 2437, args,
                     "2437 零参布局=[owner,target]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1,
                     2437, args, "需要 owner/target ∈ {0,1}");
     
    ctx->ws.boost_pierced[target] = true;
    ctx->plugin_storage[k2437PierceAudit] = 1;
     
    bool success = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ws.view_levels[target][i] > 0) {
            success = true;
            break;
        }
    }
    ctx->plugin_storage[k2437SuccessAudit] = success ? 1 : 0;
    if (!success) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->break_round_effects) {
        (void)g_core->break_round_effects(ctx, target);    
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2433, effect_2433_break_then_seal_attribute)
SKILL_EFFECT(2434, effect_2434_clear_then_seal_attack)
SKILL_EFFECT(2435, effect_2435_dispel_then_immune)
SKILL_EFFECT(2437, effect_2437_pierce_then_break)
