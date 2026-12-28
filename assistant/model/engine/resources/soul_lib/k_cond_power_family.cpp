 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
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
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 

 
 
bool armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(storage_key);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(storage_key, int{-1}).first;
    }
    int* armed_epoch = std::any_cast<int>(&it->second);
    if (!armed_epoch) {
        return true;
    }
    if (*armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    *armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

EffectResult soulmark_293_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 293 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 293);
    const int anomaly = db_at(row, 0, row.monster_id == 2697 ? 8 : -1);
    const int pct = db_at(row, 1, 100);
    const int fixed = db_at(row, 2, row.monster_id == 2611 ? 150 : -1);
    if (anomaly < 0 || fixed <= 0) {
        return EffectResult::kOk;    
    }
     
     
     
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, anomaly, pct, fixed](BattleContext* c, int bucket_owner) {
            if (!c || !g_core || !g_core->deal_pink_damage || !g_core->has_active_anomaly) {
                return;
            }
            if (bucket_owner != owner) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 293)) {
                return;
            }
            const int opp = c->opponent(owner);
            if (!roll_soul_percent(*c, 293, 0, owner, opp, pct)) {
                return;
            }
            if (!g_core->has_active_anomaly(c, opp, anomaly)) {
                return;
            }
            g_core->deal_pink_damage(c, opp, fixed, DamageKind::FIXED, owner);
        });
    return EffectResult::kOk;
}

 

 
int selected_skill_index(BattleContext* ctx, int owner) {
    if (ctx->roundChoice[owner][0] != 1  ) {
        return -1;
    }
    const int idx = ctx->roundChoice[owner][1];
    return (idx >= 0 && idx < 5) ? idx : -1;
}

bool selected_is_attack(BattleContext* ctx, int owner, int idx) {
    return ctx->getPet(owner).skills[idx].type != SkillType::Attribute;
}

void multiply_power_view(BattleContext* ctx, int owner, int num, int den) {
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * num / den;    
    }
}

EffectResult soulmark_242_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 242)) {
        return EffectResult::kOk;
    }
    const int idx = selected_skill_index(ctx, owner);
    if (idx < 0 || !selected_is_attack(ctx, owner, idx)) {
        return EffectResult::kOk;
    }
    const ElfPet& foe = ctx->getPet(ctx->opponent(owner));
    const int foe_max = resolve_pet_max_hp(foe);
    if (foe_max > 0 && foe.hp > 0 && foe.hp * 3 < foe_max) {
        multiply_power_view(ctx, owner, 2, 1);    
    }
    return EffectResult::kOk;
}

EffectResult soulmark_733_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 733)) {
        return EffectResult::kOk;
    }
    const int idx = selected_skill_index(ctx, owner);
    if (idx < 0 || !selected_is_attack(ctx, owner, idx)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, 733);
    const int pct = db_at(row, 0, row.monster_id == 3103 ? 50 : -1);
    const int mult = db_at(row, 1, 2);
    if (pct <= 0 || !roll_soul_percent(*ctx, 733, 0, owner, owner, pct)) {
        return EffectResult::kOk;
    }
    multiply_power_view(ctx, owner, mult, 1);
    return EffectResult::kOk;
}

EffectResult soulmark_134_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 134)) {
        return EffectResult::kOk;
    }
    const int idx = selected_skill_index(ctx, owner);
    if (idx < 0) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(owner).skills[idx].element[0] != 1) {
        return EffectResult::kOk;
    }
    multiply_power_view(ctx, owner, 105, 100);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(293, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_293_arm,
                    false,  true)});
SOUL_PROGRAM(242, {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_242_skill_effect),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_242_skill_effect)});
SOUL_PROGRAM(733, {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_733_skill_effect),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_733_skill_effect)});
SOUL_PROGRAM(134, {SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_134_skill_effect),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_134_skill_effect)});
