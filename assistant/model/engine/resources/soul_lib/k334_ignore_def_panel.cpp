 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 668;
constexpr int kAppliedKeyBase = 990834000;    

 
EffectResult k334_668_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const int foe_slot = ctx->on_stage[opp];
    if (foe_slot < 0 || foe_slot > 5) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(opp);
    if (foe.hp <= 0) {
        return EffectResult::kOk;
    }
    const int dedup_key = kAppliedKeyBase + opp * 8 + foe_slot;
    if (ctx->plugin_storage.count(dedup_key)) {
        return EffectResult::kOk;    
    }
    int pct = 20;
    const int my_slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (my_slot >= 0 && my_slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[my_slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            pct = db[0];
        }
    }
    ctx->plugin_storage.emplace(dedup_key, 1);
    const auto idx = NumericalPropertyIndex::DEFENSE;
    const int after = foe.numericalBase[idx] * (100 - pct) / 100;
    foe.numericalBase[idx] = after;         
    foe.numericalProperties[idx] = after;   
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k334_668_enter,
                         false,  true, SoulScope::STAGE,
                         true)});
