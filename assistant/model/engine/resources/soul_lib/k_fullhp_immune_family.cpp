 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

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


 
EffectResult k171_285_grant(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 285)) {
        return EffectResult::kOk;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, 285);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 285);
    const int anomaly_pct = db_at(row, 0, -1);
    const int drop_pct = db_at(row, 1, -1);
    if (anomaly_pct <= 0 && drop_pct <= 0) {
        return EffectResult::kOk;    
    }
     
    auto roll_at_full_hp = [owner, slot](BattleContext* c, int subsite, int pct) {
        if (!c || c->on_stage[owner] != slot) {
            return false;    
        }
        const ElfPet& pet = c->seerRobot[owner].elfPets[slot];
        return pet.hp > 0 && pet.hp >= pet.numericalBase[NumericalPropertyIndex::HP]
            && roll_soul_percent(*c, 285, subsite, owner, owner, pct);
    };
    if (anomaly_pct > 0) {
        ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                             0,  1,
                             285100,  true,
                            EffectScope::ON_STAGE,  0,
                             285, ImmunityTier::Modern,
                             nullptr, [anomaly_pct, roll_at_full_hp](BattleContext* c, int) {
                                return roll_at_full_hp(c, 0, anomaly_pct);
                            });
    }
    if (drop_pct > 0) {
        ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                             0,  1,
                             285200,  true,
                            EffectScope::ON_STAGE,  0,
                             285, ImmunityTier::Modern,
                             nullptr, [drop_pct, roll_at_full_hp](BattleContext* c, int) {
                                return roll_at_full_hp(c, 1, drop_pct);
                            });
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(285, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k171_285_grant,
                              false,  false),
                   SOUL_NODE(State::BATTLE_ROUND_START, &k171_285_grant,
                              false,  false)});
