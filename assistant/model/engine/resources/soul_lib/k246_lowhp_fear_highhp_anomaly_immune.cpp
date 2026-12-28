 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "next_round_immunity.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 826;

struct K246Row {
    int immune_rounds = 1;    
};

K246Row k246_read_row(BattleContext* ctx, int owner) {
    K246Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 2 && db[2] > 0) {
        row.immune_rounds = db[2];
    }
    if (db.size() > 3 && db[3] > 0) {
        row.immune_rounds += db[3];
    }
    return row;
}

 

EffectResult k246_826_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int half = resolve_pet_max_hp(self) / 2;
    const int opp = ctx->opponent(owner);
    if (self.hp < half) {
         
        (void)g_core->apply_anomaly_checked(
            ctx, opp, static_cast<int>(AbnormalStatusId::Fear),
            random_anomaly_duration(), owner,  100,
            ChanceSource::SoulMark);
        return EffectResult::kOk;
    }
    if (self.hp > half) {
        grant_next_anomaly_immunity(ctx, owner, k246_read_row(ctx, owner).immune_rounds,
                                    0, kMarkId, false);
    }
    return EffectResult::kOk;    
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k246_826_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
