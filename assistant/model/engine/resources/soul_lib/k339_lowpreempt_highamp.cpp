 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 708;
constexpr int kGateKeyBase = 990839000;    

 
void k339_read_row(BattleContext* ctx, int owner, int& preempt, int& amp) {
    preempt = 1;
    amp = 50;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1 && db[1] > 0) {
        preempt = db[1];
    }
    if (db.size() > 2 && db[2] > 0) {
        amp = db[2];
    }
}

 
EffectResult k339_708_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    int preempt = 1;
    int amp = 50;
    k339_read_row(ctx, owner, preempt, amp);
    if (self.hp * 2 < max_hp) {
        ctx->plugin_storage[kGateKeyBase + owner] = ctx->roundCount;    
    } else if (self.hp * 2 > max_hp) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);    
    }
    return EffectResult::kOk;
}

 
EffectResult k339_708_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const auto gate = ctx->plugin_storage.find(kGateKeyBase + owner);
    if (gate == ctx->plugin_storage.end() ||
        any_int_or(gate->second) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    int preempt = 1;
    int amp = 50;
    k339_read_row(ctx, owner, preempt, amp);
    ctx->ws.preemptive_level[owner] += preempt;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k339_708_round_start,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k339_708_move_right,
                         false,  false, SoulScope::STAGE,
                         false)});
