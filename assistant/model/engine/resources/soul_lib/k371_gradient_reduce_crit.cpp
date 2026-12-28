 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 384;
constexpr int kWiredKeyBase = 990371000;    

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
int lost_steps(const ElfPet& pet, int step_pct) {
    if (step_pct <= 0) {
        return 0;
    }
    const int max_hp = resolve_pet_max_hp(pet);
    if (max_hp <= 0 || pet.hp >= max_hp) {
        return 0;
    }
    return (max_hp - pet.hp) * 100 / (max_hp * step_pct);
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

 
EffectResult k371_384_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, a.owner, kWiredKeyBase + a.owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int step_pct = db_at(row, 0, 5);
    const int per_step = db_at(row, 1, 5);
    const int cap_pct = db_at(row, 2, 50);
    if (step_pct <= 0 || per_step <= 0 || cap_pct <= 0) {
        return EffectResult::kOk;    
    }
    const int owner = a.owner;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, step_pct, per_step, cap_pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMarkId)) {
                return;
            }
            ElfPet& self = c->getPet(bucket_owner);
            const int steps = lost_steps(self, step_pct);
            int pct = steps * per_step;
            if (pct <= 0) {
                return;    
            }
            if (pct > cap_pct) {
                pct = cap_pct;
            }
            d.reduce_general(pct);
        });
    return EffectResult::kOk;
}

 
EffectResult k371_384_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int step_pct = db_at(row, 0, 5);
    const int per_step = db_at(row, 3, 2);
    const int cap_rate = db_at(row, 4, 100);
    if (step_pct <= 0 || per_step <= 0) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->getPet(a.owner);
    int add = lost_steps(self, step_pct) * per_step;
    if (add <= 0) {
        return EffectResult::kOk;    
    }
    if (add > cap_rate) {
        add = cap_rate;
    }
    ctx->ws.crit_rate_add[a.owner] += static_cast<float>(add);
    return EffectResult::kOk;
}

 
void panel_384_pre_battle(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return;
    }
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    if (pet.soulMark.id != kMarkId) {
        return;
    }
    const std::vector<int>& db = pet.soulMark.args.owned_int_args;
    if (db.size() < 7) {
        return;    
    }
    if (db[5] > 0) {
        pet.numericalBase[NumericalPropertyIndex::PHYSICAL_ATTACK] += db[5];
        pet.numericalProperties[NumericalPropertyIndex::PHYSICAL_ATTACK] += db[5];
    }
    if (db[6] > 0) {
        pet.numericalBase[NumericalPropertyIndex::HP] += db[6];
        pet.numericalProperties[NumericalPropertyIndex::HP] += db[6];
    }
}

}   

 
 
SOUL_PRE_BATTLE(kMarkId, PreBattlePhase::STAT_MODIFY, panel_384_pre_battle);
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k371_384_enter,
                         false,  true, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_ROUND_START, &k371_384_round_start,
                         false,  false, SoulScope::STAGE,
                         false)});
