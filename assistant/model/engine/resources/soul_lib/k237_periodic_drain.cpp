 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 665;

struct K237Row {
    int period = 2;
    int drain_denom = 3;
};

K237Row k237_read_row(BattleContext* ctx, int owner) {
    K237Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.period = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        row.drain_denom = db[1];
    }
    return row;
}

 

EffectResult k237_665_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const K237Row row = k237_read_row(ctx, owner);
    if (row.period <= 0 || ctx->roundCount % row.period != 0) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(opp);
    if (self.hp <= 0 || foe.hp <= 0) {
        return EffectResult::kOk;
    }
    const int drain = resolve_pet_max_hp(foe) / row.drain_denom;
    (void)absorb_hp::take(ctx, owner, opp, drain, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k237_665_round_start,
                         false,  false, SoulScope::STAGE,
                         true)});
