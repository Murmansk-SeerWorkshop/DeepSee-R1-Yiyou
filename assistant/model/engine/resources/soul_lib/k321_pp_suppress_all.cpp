 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 360;

 
EffectResult k321_360_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - a.owner;
    ElfPet& foe = ctx->getPet(opp);
    if (foe.hp <= 0) {
        return EffectResult::kOk;
    }
    int drain = 1;
    const int slot = ctx->find_pet_with_soulmark(a.owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[a.owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 1 && db[1] > 0) {
            drain = db[1];
        }
    }
    for (int i = 0; i < 5; ++i) {
        if (foe.skills[i].pp > 0) {
            foe.skills[i].pp = (foe.skills[i].pp > drain) ? foe.skills[i].pp - drain : 0;
        }
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k321_360_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
