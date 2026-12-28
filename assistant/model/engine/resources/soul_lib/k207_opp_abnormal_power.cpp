 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 

EffectResult k207_301_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 301)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5 || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (!ctx->has_any_active_abnormal_status(1 - owner)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(301, {SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k207_301_skill_effect),
                   SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k207_301_skill_effect)});
