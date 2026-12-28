 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 364;

 
EffectResult k299_364_grant(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(a.owner, ImmunityType::STAT_DROP, coverage_all(),
                         0,  1,  0,
                         false, EffectScope::ON_STAGE,
                         0,  kMarkId);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k299_364_grant,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k299_364_grant,
                         false,  false, SoulScope::STAGE,
                         true)});
