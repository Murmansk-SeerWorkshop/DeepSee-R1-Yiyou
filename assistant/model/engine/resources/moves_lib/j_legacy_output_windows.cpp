#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <cstdlib>
#include <vector>

namespace {

 
void j40_zero_random_pp_slots(BattleContext* ctx, int target, int want, int actor) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || want <= 0) {
        return;
    }
    std::vector<int> slots{0, 1, 2, 3, 4};
    const int n = std::min(want, static_cast<int>(slots.size()));
    for (int i = 0; i < n; ++i) {
        const int j = choose_skill_range(*ctx, 1589, 0, actor, target, i, static_cast<int>(slots.size()) - 1);
        std::swap(slots[static_cast<std::size_t>(i)], slots[static_cast<std::size_t>(j)]);
        (void)g_core->pp_zero_slot(ctx, target, slots[static_cast<std::size_t>(i)], actor);
    }
}

 
 
EffectResult effect_1589_anomaly_gate_random_pp_zero(BattleContext* ctx,
                                                     const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1589, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1589, args,
                     "1589 布局=[owner,target,项数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int slots = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1589, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(slots > 0, 1589, args, "需要 项数 > 0");
    if (!ctx->has_any_active_abnormal_status(target)) {
        return EffectResult::kOk;    
    }
    j40_zero_random_pp_slots(ctx, target, slots, owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1522_fixed_double_on_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1522, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1522, args,
                     "1522 布局=[owner,target,固伤,阈值]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int fixed = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1522, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed > 0 && threshold > 0, 1522, args, "需要 固伤/阈值 > 0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, owner,
        ctx->roundCount, 1, true, [owner, target, fixed, threshold](BattleContext* c, const BattleEvent& e) {
            if (e.actor != owner || e.target != target || c->getPet(target).hp <= 0) return;
            const int amount = c->resolvedDamage.final > threshold ? fixed * 2 : fixed;
            g_core->deal_pink_damage(c, target, amount, DamageKind::FIXED, owner);
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner], 1522);
    return EffectResult::kOk;
}

 
 
EffectResult effect_708_heal_low_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 708, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 708, args,
                     "708 布局=[owner,target,点数,低体分母]");
    const int self = args.int_args[0];
    const int points = args.int_args[2];
    const int low_denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     708, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0 && low_denom > 0, 708, args, "需要 点数/低体分母 > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const bool low = ctx->getPet(self).hp < max_hp_of(ctx, self) / low_denom;
    (void)g_core->heal_amount(ctx, self, low ? points * 2 : points);    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1589, effect_1589_anomaly_gate_random_pp_zero)
SKILL_EFFECT(1522, effect_1522_fixed_double_on_damage)
SKILL_EFFECT(708, effect_708_heal_low_double)
