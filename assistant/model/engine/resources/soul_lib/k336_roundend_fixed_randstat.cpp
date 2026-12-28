 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 690;

 
int rand_distinct_slots(BattleContext& ctx, int owner, int n, int* out) {
    bool used[6] = {false, false, false, false, false, false};
    int done = 0;
    for (int i = 0; i < n && done < 6; ++i) {
        int s;
        do {
            s = choose_soul_range(ctx, kMarkId, 0, owner, owner, 0, 5);
        } while (used[s]);
        used[s] = true;
        out[done++] = s;
    }
    return done;
}

 
EffectResult k336_690_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    int fixed = 200;
    int count = 3;
    int gain = 1;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            fixed = db[0];
        }
        if (db.size() > 1 && db[1] > 0) {
            count = db[1];
        }
        if (db.size() > 2 && db[2] > 0) {
            gain = db[2];
        }
    }
    (void)g_core->deal_pink_damage(ctx, opp, fixed, DamageKind::FIXED, owner);
    int picked[6] = {};
    const int done = rand_distinct_slots(*ctx, owner, count, picked);
    for (int i = 0; i < done; ++i) {
        (void)g_core->stat_change(ctx, owner, picked[i], gain);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k336_690_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
