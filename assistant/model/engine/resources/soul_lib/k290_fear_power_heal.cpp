 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 652;

 
void k290_read_row(BattleContext* ctx, int owner, int& gate_code, int& mult,
                   int& heal) {
    gate_code = static_cast<int>(AbnormalStatusId::Fear);
    mult = 2;
    heal = 150;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        gate_code = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        mult = db[1];
    }
    if (db.size() > 2 && db[2] > 0) {
        heal = db[2];
    }
}

 
EffectResult k290_652_skill_effect(BattleContext* ctx, const SoulNodeArgs& a) {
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
    if (idx < 0 || idx >= 5 ||
        ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    int gate_code = static_cast<int>(AbnormalStatusId::Fear);
    int mult = 2;
    int heal = 150;
    k290_read_row(ctx, owner, gate_code, mult, heal);
    if (!g_core->has_active_anomaly(ctx, opp, gate_code)) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * mult;    
    }
    return EffectResult::kOk;
}

 
EffectResult k290_652_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    int gate_code = static_cast<int>(AbnormalStatusId::Fear);
    int mult = 2;
    int heal = 150;
    k290_read_row(ctx, owner, gate_code, mult, heal);
    (void)g_core->heal_amount(ctx, owner, heal);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_FIRST_SKILL_EFFECT, &k290_652_skill_effect),
              SOUL_NODE(State::BATTLE_SECOND_SKILL_EFFECT, &k290_652_skill_effect),
              SOUL_NODE(State::BATTLE_ROUND_START, &k290_652_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
