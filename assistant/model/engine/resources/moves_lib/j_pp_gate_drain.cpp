 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

namespace {

 
void j68_drain_points(BattleContext* ctx, int owner, int opp, int points) {
    (void)absorb_hp::take(ctx, owner, opp, points, DamageKind::FIXED);
}

 
bool j68_any_pp_below(BattleContext* ctx, int opp, int threshold) {
    if (!ctx || opp < 0 || opp > 1 || threshold <= 0) {
        return false;
    }
    for (const Skills& s : ctx->getPet(opp).skills) {
        if (s.id > 0 && s.pp >= 0 && s.pp < threshold) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult effect_1450_pp_gate_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1450, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1450, args,
                     "1450 布局=[owner,target,点数,门槛]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1450, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0 && threshold > 0, 1450, args, "需要 点数/门槛 > 0");
    j68_drain_points(ctx, owner, opp, points);
    if (j68_any_pp_below(ctx, opp, threshold)) {
        j68_drain_points(ctx, owner, opp, points);    
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1632_pp_gate_extra_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1632, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1632, args,
                     "1632 布局=[owner,target,点数,门槛,额外]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    const int threshold = args.int_args[3];
    const int extra = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1632, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points > 0 && extra > 0, 1632, args, "需要 点数/额外 > 0");
    j68_drain_points(ctx, owner, opp, points);
    if (j68_any_pp_below(ctx, opp, threshold)) {
        j68_drain_points(ctx, owner, opp, extra);    
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1450, effect_1450_pp_gate_drain)
SKILL_EFFECT(1632, effect_1632_pp_gate_extra_drain)
