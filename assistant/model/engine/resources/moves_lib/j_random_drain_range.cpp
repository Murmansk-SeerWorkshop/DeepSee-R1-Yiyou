#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

constexpr int k1694AuditBase = 990169400;    

 
inline bool j223_has_stat_boost(const BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

void j223_drain_points(BattleContext* ctx, int owner, int opp, int points) {
    (void)absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED);
}

 
 
EffectResult effect_1694_random_drain_range(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1694, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1694, args,
                     "1694 布局=[owner,target,lo,hi,lo_boost,hi_boost]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    const int lo_boost = args.int_args[4];
    const int hi_boost = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1694, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(lo > 0 && hi >= lo && lo_boost > 0 && hi_boost >= lo_boost, 1694, args,
                     "需要 0 < lo <= hi 且 0 < lo_boost <= hi_boost");

    const bool boosted = j223_has_stat_boost(ctx, owner);
    const int range_lo = boosted ? lo_boost : lo;
    const int range_hi = boosted ? hi_boost : hi;
    const int amount = choose_skill_range(*ctx, 1694, 0, owner, target, range_lo, range_hi,
                                          ChanceSingleton::SkipDraw);

    ctx->plugin_storage[k1694AuditBase + owner * 2] = amount;
    ctx->plugin_storage[k1694AuditBase + owner * 2 + 1] = boosted ? 1 : 0;
    j223_drain_points(ctx, owner, target, amount);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1694, effect_1694_random_drain_range)
