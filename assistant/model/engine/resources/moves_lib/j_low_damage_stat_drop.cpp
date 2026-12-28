 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

#include <memory>

namespace {

constexpr int k501AuditBase = 990501100;    

 
 
constexpr int k501OfficialCodeToSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
EffectResult effect_501_low_damage_stat_drop(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 501, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 501, args,
                     "501 布局=[owner,target,伤害阈值,官方槽码,降级数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int code = args.int_args[3];
    const int amount = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     501, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold >= 0, 501, args, "需要 伤害阈值 ≥ 0");
    EFFECT_ARG_GUARD(code >= 0 && code < 6, 501, args,
                     "官方槽码 " + std::to_string(code) + " 越界（0..5）");
    EFFECT_ARG_GUARD(amount > 0, 501, args, "需要 降级数 > 0");

    const int slot = k501OfficialCodeToSlot[code];
    auto armed = std::make_shared<bool>(true);
    auto registered_round = std::make_shared<int>(ctx->roundCount);
    ctx->register_damage_effect(
        DamagePhase::DETECT, self, DamageEffectCategory::DETECT,
        [self, opp, threshold, slot, amount, armed, registered_round](
            BattleContext* c, int bucket_owner) {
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
            c->plugin_storage[k501AuditBase + self] = d.final;
            if (d.final < threshold && g_core && g_core->stat_drop) {
                (void)g_core->stat_drop(c, opp, slot, amount,  self);
            }
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(501, effect_501_low_damage_stat_drop)
