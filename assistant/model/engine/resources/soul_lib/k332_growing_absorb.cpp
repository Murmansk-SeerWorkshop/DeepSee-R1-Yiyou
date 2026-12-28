 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 688;
constexpr int kNumKeyBase = 990832000;    

 
EffectResult k332_688_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ElfPet& foe = ctx->getPet(opp);
    if (foe.hp <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    int denom = 9;
    int step_denom = 9;
    int cap_num = 3;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            denom = db[0];
        }
        if (db.size() > 1 && db[1] > 0) {
            step_denom = db[1];
        }
        if (db.size() > 2 && db[2] > 0) {
            cap_num = db[2];
        }
    }
    const int step = (step_denom > 0) ? denom / step_denom : 1;    
    if (step <= 0) {
        return EffectResult::kOk;
    }
    const int key = kNumKeyBase + owner;
    int num = any_int_or(ctx->plugin_storage[key], 0);
    num = (num + step > cap_num) ? cap_num : num + step;
    ctx->plugin_storage[key] = num;
    const int foe_max = resolve_pet_max_hp(foe);
    (void)absorb_hp::take(ctx, owner, opp, foe_max * num / denom, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_END, &k332_688_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
