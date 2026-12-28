 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 249;

 
EffectResult k297_249_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    bool raised = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount && !raised; ++i) {
        raised = ctx->ability_levels[owner][i] > 0;
    }
    if (!raised) {
        return EffectResult::kOk;    
    }
    int denom = 4;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 1 && db[1] > 0) {
            denom = db[1];
        }
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->heal_amount(ctx, owner, max_hp / denom);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k297_249_skill_effect,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k297_249_skill_effect,
                         false,  false, SoulScope::STAGE,
                         true)});
