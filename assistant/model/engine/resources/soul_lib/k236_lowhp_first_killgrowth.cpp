 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 648;
constexpr int kGateBase = 990760400;    

struct K236Row {
    int first_amount = 1;
    int growth = 2;
};

K236Row k236_read_row(BattleContext* ctx, int owner) {
    K236Row row;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return row;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        row.first_amount = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        row.growth = db[1];
    }
    return row;
}

 

EffectResult k236_648_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int self_hp = ctx->getPet(owner).hp;
    const int foe_hp = ctx->getPet(ctx->opponent(owner)).hp;
    if (self_hp > 0 && self_hp < foe_hp) {
        ctx->plugin_storage[kGateBase + owner] = ctx->roundCount;
    }
    return EffectResult::kOk;
}

 

EffectResult k236_648_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto gate = ctx->plugin_storage.find(kGateBase + owner);
    if (gate == ctx->plugin_storage.end()) {
        return EffectResult::kOk;
    }
    if (any_int_or(gate->second) != ctx->roundCount) {
        ctx->plugin_storage.erase(gate);    
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += k236_read_row(ctx, owner).first_amount;
    return EffectResult::kOk;
}

 

EffectResult k236_648_after_defeated(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    if (find_defeated_foe_slot(ctx, owner) < 0) {
        return EffectResult::kOk;    
    }
    (void)g_core->stat_change(ctx, owner,  0, k236_read_row(ctx, owner).growth);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k236_648_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k236_648_move_right,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_AFTER_DEFEATED, &k236_648_after_defeated,
                         false,  false, SoulScope::STAGE,
                         true)});
