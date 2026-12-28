 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kMarkId = 308;
constexpr int kPoison = static_cast<int>(AbnormalStatusId::Poison);    

EffectResult k212_308_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5
        || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (!g_core->has_active_anomaly(ctx, ctx->opponent(owner), kPoison)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * 2;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT,
                             &k212_308_skill_effect),
                       SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT,
                                 &k212_308_skill_effect)});
