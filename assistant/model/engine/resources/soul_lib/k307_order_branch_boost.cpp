 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 843;

 
EffectResult k307_843_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    int step = 1;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            step = db[0];
        }
    }
    const PreemptiveRight pr = ctx->preemptive_right;
    const bool i_am_first =
        (owner == 0 && pr == PreemptiveRight::SEER_ROBOT_1) ||
        (owner == 1 && pr == PreemptiveRight::SEER_ROBOT_2);
    const bool i_am_second =
        (owner == 0 && pr == PreemptiveRight::SEER_ROBOT_2) ||
        (owner == 1 && pr == PreemptiveRight::SEER_ROBOT_1);
    if (i_am_first) {
        (void)g_core->stat_change(ctx, owner,  2, step);    
        (void)g_core->stat_change(ctx, owner,  3, step);    
    } else if (i_am_second) {
        (void)g_core->stat_change(ctx, owner,  1, step);    
        (void)g_core->stat_change(ctx, owner,  4, step);    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k307_843_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
