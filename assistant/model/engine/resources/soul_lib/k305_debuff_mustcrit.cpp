 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 290;

 
EffectResult k305_290_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    bool debuffed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount && !debuffed; ++i) {
        debuffed = ctx->ability_levels[opp][i] < 0;
    }
    if (!debuffed) {
        return EffectResult::kOk;    
    }
    int pct = 100;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 1 && db[1] > 0) {
            pct = db[1];
        }
    }
    if (!roll_soul_percent(*ctx, kMarkId, 0, owner, owner, pct)) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k305_290_skill_effect,
                         false,  false, SoulScope::STAGE,
                         false)});
