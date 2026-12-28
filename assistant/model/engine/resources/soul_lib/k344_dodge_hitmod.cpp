 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 352;

 
EffectResult k344_352_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    int permille = 500;
    int amp_permille = 200;    
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            permille = db[0];
        }
        if (db.size() > 2) {
            amp_permille = db[2];
        }
    }
     
    ctx->ws.hit_rate_mod_attack[opp] = 1.0f - static_cast<float>(permille) / 1000.0f;
     
     
    if (amp_permille > 0) {
        int(&reduce)[4] = ctx->ws.damage_reduce_add[owner];
        for (int i = 0; i < 4; ++i) {
            if (reduce[i] == 0) {
                reduce[i] = -amp_permille / 10;
                break;
            }
        }
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k344_352_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
