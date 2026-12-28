 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

#include <memory>

namespace {

constexpr int k107AuditBase = 990107100;    

 
 
EffectResult effect_107_low_damage_level_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 107, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 107, args,
                     "107 布局=[owner,target,伤害阈值,能力槽]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int slot = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     107, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0, 107, args, "需要 伤害阈值 > 0");
    EFFECT_ARG_GUARD(slot >= 0 && slot < BattleContext::kAbilityLevelSlotCount, 107, args,
                     "需要 能力槽 ∈ [0,6)");
    auto armed = std::make_shared<bool>(true);
    auto registered_round = std::make_shared<int>(ctx->roundCount);
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, opp, threshold, slot, armed, registered_round](BattleContext* c,
                                                              int bucket_owner) {
            if (!c || bucket_owner != self || !*armed) {
                return;
            }
            if (c->roundCount != *registered_round) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != self || d.defenderId != opp || !d.isRed) {
                return;
            }
            *armed = false;
            c->plugin_storage[k107AuditBase + self] = d.final;
            if (d.final < threshold && g_core && g_core->stat_change) {
                (void)g_core->stat_change(c, self, slot,  1);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(107, effect_107_low_damage_level_up)
