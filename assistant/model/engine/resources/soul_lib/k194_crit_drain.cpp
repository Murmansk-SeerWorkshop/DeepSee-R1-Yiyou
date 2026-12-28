 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.monster_id = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
EffectResult soulmark_619_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 619);
    const int drain_pct = db_at(row, 1, 0);


     
    if (drain_pct > 0 && g_core && g_core->heal_amount) {
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, drain_pct](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, 619)) {
                    return;
                }
                (void)g_core->heal_amount(c, owner, d.final * drain_pct / 100);
            });
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_619_action_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 619)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, 619);
    const int crit_pct = db_at(row, 0, 0);
    if (crit_pct > 0 && roll_soul_percent(*ctx, 619, 0, owner, owner, crit_pct)) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(619, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_619_arm),
                   SoulMarkNodeRef(State::BATTLE_FIRST_ACTION_START,
                                   &soulmark_619_action_start),
                   SoulMarkNodeRef(State::BATTLE_SECOND_ACTION_START,
                                   &soulmark_619_action_start)});
