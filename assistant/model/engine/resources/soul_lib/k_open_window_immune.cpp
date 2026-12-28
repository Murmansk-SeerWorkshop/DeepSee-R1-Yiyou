 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
struct HostRow {
    const std::vector<int>* db = nullptr;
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
    row.valid = true;
    return row;
}

int db_at(const std::vector<int>* db, int idx, int fallback) {
    if (db && idx >= 0 && idx < static_cast<int>(db->size())) {
        return (*db)[idx];
    }
    return fallback;
}

 
EffectResult k163_270_enter(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 270);
    const int rounds = db_at(row.db, 1, 2);
    if (rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                         0,  rounds,  270,
                         true, EffectScope::ON_STAGE,  0,
                         270);
    return EffectResult::kOk;
}

 
EffectResult k163_261_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 261)) {
        return EffectResult::kOk;
    }
    const int max_hp = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]].numericalBase[
        NumericalPropertyIndex::HP];
    if (max_hp > 0) {
        (void)g_core->heal_amount(ctx, owner, max_hp / 10);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(270, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k163_270_enter)});
SOUL_PROGRAM(261, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &k163_261_round_start)});
