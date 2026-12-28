 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 289;
constexpr int kOnceKeyBase = 990843000;    

 
EffectResult k343_289_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int once_key = kOnceKeyBase + owner;
    if (ctx->plugin_storage.count(once_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(once_key, 1);
    int rounds = 2;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            rounds = db[0];
        }
    }
    (void)g_core->seal_skill(ctx,  owner,  1 - owner,
                              kMarkId,  true,
                              false,  0,
                              rounds,  true,
                              -1, EffectScope::ON_STAGE,
                              false,  100,
                              false);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k343_289_enter,
                         false,  true)});
