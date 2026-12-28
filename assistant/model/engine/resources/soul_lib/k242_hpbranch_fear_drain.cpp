 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1414;
constexpr int kCombatStatCount = 6;

struct K242Row {
    int chance = 75;
    int drain_denom = 3;
};

K242Row k242_read_row(BattleContext* ctx, int owner) {
    K242Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.chance = db[0];
    }
    if (db.size() > 2 && db[2] > 0) {
        row.drain_denom = db[2];
    }
    return row;
}

 
void drop_all_stats(BattleContext* ctx, int owner, int target) {
    if (!g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < kCombatStatCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, 1, owner);
    }
}

 

EffectResult k242_1414_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->apply_anomaly_checked
        || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    ElfPet& foe = ctx->getPet(ctx->opponent(owner));
    if (self.hp <= 0 || foe.hp <= 0) {
        return EffectResult::kOk;
    }
    const K242Row row = k242_read_row(ctx, owner);
    const int opp = ctx->opponent(owner);

    if (self.hp > foe.hp) {
         
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, static_cast<int>(AbnormalStatusId::Fear),
            random_anomaly_duration(), owner, row.chance, ChanceSource::SoulMark);
        if (!anomaly_triggered(r)) {
            drop_all_stats(ctx, owner, opp);
        }
        return EffectResult::kOk;
    }
    if (self.hp < foe.hp) {
         
        if (roll_soul_percent(*ctx, kMarkId, 0, owner, opp, row.chance)) {
            const int drain = resolve_pet_max_hp(foe) / row.drain_denom;
            (void)absorb_hp::take(ctx, owner, opp, drain, DamageKind::PERCENT_VALUE);
        } else {
            drop_all_stats(ctx, owner, opp);
        }
    }
    return EffectResult::kOk;    
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k242_1414_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
