#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>
#include <numerical-calculation/calculation.h>

namespace {

constexpr int k1481AuditBase = 990148100;    

 
bool j196_foe_has_drop(const BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1481_prob_damage_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1481, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1481, args,
                     "1481 布局=[owner,target,概率]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1481, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct > 0 && pct <= 100, 1481, args, "需要 概率∈(0,100]");
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, pct, seq=ctx->skill_use_seq[owner]](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || seq != c->skill_use_seq[owner]) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;    
            }
            int p = pct;
            if (j196_foe_has_drop(c, target)) {
                p = std::min(100, p * 2);    
            }
            const bool rolled = (p >= 100) || roll_skill_gate(*c, 1481, 0, owner, target, p, 100);
            c->plugin_storage[k1481AuditBase + owner] = (rolled ? 1000 : 0) + p;
            if (rolled) {
                c->resolvedDamage.final =
                    checked_pct_mul(c->resolvedDamage.final, 100, "effect_1481");
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1481, effect_1481_prob_damage_double)
