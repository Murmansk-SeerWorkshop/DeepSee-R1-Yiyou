 
 
 
 
 
#include "common.h"
#include <algorithm>
namespace {
constexpr int kMarkId = 2381;
EffectResult grant(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) return EffectResult::kOk;
    ctx->grant_immunity(a.owner, ImmunityType::ANOMALY, coverage_all(),
                        0, 0, 238101, true, EffectScope::ON_STAGE,
                        0, kMarkId, ImmunityTier::Modern);
    ctx->grant_immunity(a.owner, ImmunityType::STAT_DROP, coverage_all(),
                        0, 0, 238102, true, EffectScope::ON_STAGE,
                        0, kMarkId, ImmunityTier::Modern);
    return EffectResult::kOk;
}
EffectResult recover_pp(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) return EffectResult::kOk;
    for (auto& skill : ctx->getPet(a.owner).skills) {
        skill.pp = std::min(skill.maxPP, skill.pp + 2);
    }
    return EffectResult::kOk;
}
}   
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &grant,
                        false, true, SoulScope::STAGE,  true),
              SOUL_NODE(State::BATTLE_ROUND_START, &recover_pp,
                        false, false, SoulScope::STAGE,  true)});
