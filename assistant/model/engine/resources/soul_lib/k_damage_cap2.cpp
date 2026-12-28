 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 


#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>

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
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
 
 

bool already_armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    if (!pet.soulmark_storage.count(storage_key)) {
        pet.soulmark_storage[storage_key] = 0;
    }
    int& armed_epoch = std::any_cast<int&>(pet.soulmark_storage[storage_key]);
    if (armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

 

 
 
bool executed_is_attack(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[side] != static_cast<int>(SkillType::Attribute);
}

 
 
 
 
bool selected_is_attack(const BattleContext* ctx, int side) {
    constexpr int kActionSelectSkill = 1;    
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    if (ctx->roundChoice[side][0] != kActionSelectSkill) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= static_cast<int>(
            ctx->seerRobot[side].elfPets[ctx->on_stage[side]].skills.size())) {
        return false;
    }
    return ctx->seerRobot[side].elfPets[ctx->on_stage[side]]
        .skills[static_cast<std::size_t>(idx)].type != SkillType::Attribute;
}

 
bool selected_is_attribute(const BattleContext* ctx, int side) {
    constexpr int kActionSelectSkill = 1;
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    if (ctx->roundChoice[side][0] != kActionSelectSkill) {
        return false;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= static_cast<int>(
            ctx->seerRobot[side].elfPets[ctx->on_stage[side]].skills.size())) {
        return false;
    }
    return ctx->seerRobot[side].elfPets[ctx->on_stage[side]]
        .skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute;
}

 
bool attacker_pierces_damage_limit(const BattleContext* c, int attacker_id) {
    return attacker_id >= 0 && attacker_id <= 1
        && c->ws.attack_credential[attacker_id].ignore_damage_limit;
}

 
 
 

void register_foe_attack_cap(BattleContext* ctx, int owner, int mark_id, int cap_denom) {
    if (cap_denom <= 0) {
        return;
    }
    ctx->register_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [mark_id, cap_denom](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, mark_id)) {
                return;
            }
             
            if (d.attackerId != 1 - bucket_owner || !executed_is_attack(c, d.attackerId)) {
                return;
            }
            const int cap = resolve_pet_max_hp(c->getPet(bucket_owner)) / cap_denom;
            if (d.final <= cap) {
                return;
            }
            if (attacker_pierces_damage_limit(c, d.attackerId)) {
                return;    
            }
            d.final = cap;
        });
}

 

constexpr int k928ImmuneHandle = 928100;    

 
EffectResult soulmark_928_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (already_armed_this_epoch(ctx, owner, 928 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 928);
    const int cap_denom = db_at(row, 0, 2);
    register_foe_attack_cap(ctx, owner, 928, cap_denom);
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_928_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 928)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ctx->grant_immunity(
        owner, ImmunityType::ANOMALY, coverage_all(),
         0,           
         1,        
         k928ImmuneHandle,
         true,
        EffectScope::ON_STAGE,        
         0,
         928,
        ImmunityTier::Modern,         
        [opp](const BattleContext* c, int) {
            return selected_is_attribute(c, opp);
        });
    return EffectResult::kOk;
}

 

 
EffectResult soulmark_1191_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (already_armed_this_epoch(ctx, owner, 1191 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1191);
    const int cap_denom = db_at(row, 0, 2);
    register_foe_attack_cap(ctx, owner, 1191, cap_denom);
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_1191_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1191)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (!selected_is_attack(ctx, opp)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1191);
    const int zero_count = db_at(row, 1, 1);
    if (zero_count <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(opp);
    std::vector<ChanceOption> pp_slots;
    for (int i = 0; i < static_cast<int>(foe.skills.size()); ++i) {
        if (foe.skills[static_cast<std::size_t>(i)].pp > 0) {
            pp_slots.push_back({i, 1});
        }
    }
    int done = 0;
    int guard = 0;
    while (done < zero_count && !pp_slots.empty() && guard < 100) {
        ++guard;
        const int slot = choose_soul_slot(*ctx, 1191, 0, owner, opp, pp_slots);
        Skills& sk = foe.skills[static_cast<std::size_t>(slot)];
        if (sk.pp > 0) {
            (void)g_core->pp_zero_slot(ctx, opp, slot, owner);
            ++done;
        }
        pp_slots.erase(std::find_if(pp_slots.begin(), pp_slots.end(),
                                   [slot](const ChanceOption& option) { return option.id == slot; }));
    }
    return EffectResult::kOk;
}

 

struct Cap2Runtime {
    int armed_epoch = -1;         
    bool round_cap_active = false;    
};

Cap2Runtime& cap2_runtime(BattleContext* ctx, int owner) {
    ElfPet& pet = ctx->getPet(owner);
    constexpr int kSlotKey = 1938 * 100 + 1;
    if (!pet.soulmark_storage.count(kSlotKey)) {
        pet.soulmark_storage[kSlotKey] = Cap2Runtime{};
    }
    return std::any_cast<Cap2Runtime&>(pet.soulmark_storage[kSlotKey]);
}

 
EffectResult soulmark_1938_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    Cap2Runtime& rt = cap2_runtime(ctx, owner);
    if (rt.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return EffectResult::kOk;
    }
    rt.armed_epoch = ctx->pipeline_valid_id[owner];
    const HostRow row = host_row(ctx, args, 1938);
    const int cap_denom = db_at(row, 2, 2);
    if (cap_denom <= 0) {
        return EffectResult::kOk;
    }
    ctx->register_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [cap_denom](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 1938)) {
                return;
            }
            const int cap = resolve_pet_max_hp(c->getPet(bucket_owner)) / cap_denom;
            if (d.final <= cap) {
                return;
            }
            if (attacker_pierces_damage_limit(c, d.attackerId)) {
                return;    
            }
            if (!cap2_runtime(c, bucket_owner).round_cap_active) {
                return;    
            }
            d.final = cap;
        });
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_1938_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1938)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1938);
    const int gate_denom = db_at(row, 1, 2);
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    Cap2Runtime& rt = cap2_runtime(ctx, owner);
    rt.round_cap_active = self.hp > 0 && gate_denom > 0 && self.hp * gate_denom > max_hp;
    return EffectResult::kOk;
}

}   

 
 
 
 
SOUL_PROGRAM(928, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_928_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_928_round_start,
                     false,  false, SoulScope::STAGE,
                     true)});    
SOUL_PROGRAM(1191, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1191_arm,
                      false,  true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1191_round_start)});
SOUL_PROGRAM(1938, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1938_arm,
                      false,  true),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1938_round_start)});
