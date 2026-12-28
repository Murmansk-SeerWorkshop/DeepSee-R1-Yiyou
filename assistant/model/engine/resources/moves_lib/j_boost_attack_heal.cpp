 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k489AuditBase = 990489100;    

bool j200_has_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_489_boost_attack_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 489, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 489, args,
                     "489 布局=[owner,target,回血分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     489, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 489, args, "需要 分母 > 0");
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, opp, denom](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != self || d.defenderId != opp || !d.isRed) {
                return;    
            }
            if (!j200_has_boost(c, self)) {
                return;    
            }
            if (!g_core || !g_core->heal_amount) {
                return;
            }
            const int before = c->getPet(self).hp;
            const int heal = max_hp_of(c, self) / denom;
            if (heal <= 0) {
                return;
            }
            (void)g_core->heal_amount(c, self, heal);
            if (c->getPet(self).hp > before) {
                const auto it = c->plugin_storage.find(k489AuditBase + self);
                const int n = (it == c->plugin_storage.end()) ? 0 : any_int_or(it->second);
                c->plugin_storage[k489AuditBase + self] = n + 1;
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(489, effect_489_boost_attack_heal)
