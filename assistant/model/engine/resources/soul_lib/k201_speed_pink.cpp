 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kSpeedSlot = 4;    

 

EffectResult k201_334_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 334)) {
        return EffectResult::kOk;
    }
    if (ctx->ability_levels[owner][kSpeedSlot] <= 0) {
        return EffectResult::kOk;    
    }
    const int opp = ctx->opponent(owner);
    const int foe_max = resolve_pet_max_hp(ctx->getPet(opp));
    if (foe_max <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, foe_max / 6, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(334, {SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k201_334_round_end)});
