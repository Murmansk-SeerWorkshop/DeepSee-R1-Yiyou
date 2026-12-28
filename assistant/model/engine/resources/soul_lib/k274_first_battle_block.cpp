 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kMarkId = 620;
constexpr int kCountsFallback = 2;    
constexpr int kFirstBattleFlagBase = 990274000;    

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, int owner, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    int slot = ctx->find_pet_with_soulmark(owner, mark_id);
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

 
EffectResult k274_620_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    const int owner = a.owner;
    if (!ctx || owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->is_boss_challenge) {
        return EffectResult::kOk;    
    }
    const int flag_key = kFirstBattleFlagBase + owner;
    if (ctx->plugin_storage.count(flag_key)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, owner, kMarkId);
    if (!row.valid) {
        return EffectResult::kOk;
    }
    const int counts = db_at(row, 0, kCountsFallback);
    if (counts <= 0) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(flag_key, 1);
     
    ctx->grant_immunity(owner, ImmunityType::DAMAGE, attack_damage_coverage(),
                          0,  0,
                          0,  false,
                         EffectScope::ON_STAGE,  counts,
                          kMarkId);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k274_620_enter,
                         false,  true, SoulScope::STAGE,
                         false)});
