 
 
 
 
 
 
 
#include "common.h"

namespace {
constexpr int kMarkId = 2433;

EffectResult cleanse_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->dispel_active_anomalies ||
        a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    (void)g_core->dispel_active_anomalies(ctx, a.owner);
    return EffectResult::kOk;
}
}   

SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &cleanse_round_start,
                         false,  false, SoulScope::STAGE,
                         true)});
