 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
 
 
 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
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


 
EffectResult k180_608_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    ElfPet& pet = ctx->getPet(owner);
    constexpr int kEpochKey = 608 * 100 + 9;
    auto it = pet.soulmark_storage.find(kEpochKey);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(kEpochKey, int{-1}).first;
    }
    if (int* epoch = std::any_cast<int>(&it->second)) {
        if (*epoch == ctx->pipeline_valid_id[owner]) {
            return EffectResult::kOk;
        }
        *epoch = ctx->pipeline_valid_id[owner];
    }
    const HostRow row = host_row(ctx, a, 608);
    const int threshold = db_at(row, 0, 300);
    const int denom = db_at(row, 1, 3);
    if (threshold <= 0 || denom <= 0) {
        return EffectResult::kOk;    
    }
    ctx->register_damage_effect(
        DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [threshold, denom](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 608)) {
                return;
            }
            if (d.final < threshold) {
                 
                d.base = 0;
                d.afterAdd = 0;
                d.afterMul = 0;
                d.final = 0;
                d.addPct = 0;
                d.mulCoef = 0.0;
                return;
            }
             
            if (d.attackerId >= 0 && d.attackerId <= 1 && g_core
                && g_core->deal_pink_damage) {
                const int reflected = d.final / denom;
                if (reflected > 0) {
                    g_core->deal_pink_damage(c, d.attackerId, reflected,
                                             DamageKind::FIXED, bucket_owner);
                }
            }
        });
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(608, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k180_608_arm,
                              false,  true)});
