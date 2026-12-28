 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 347;
constexpr int kGateKeyBase = 990771000;     
constexpr int kEntryKeyBase = 990772000;    
constexpr int kWiredKeyBase = 990773000;    

 
EffectResult k271_347_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int self_hp = ctx->getPet(owner).hp;
    const int foe_hp = ctx->getPet(1 - owner).hp;
    if (self_hp > 0 && self_hp < foe_hp) {
        ctx->plugin_storage[kGateKeyBase + owner] = ctx->roundCount;
    }
    return EffectResult::kOk;
}

 
EffectResult k271_347_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto gate = ctx->plugin_storage.find(kGateKeyBase + owner);
    if (gate == ctx->plugin_storage.end() ||
        any_int_or(gate->second) != ctx->roundCount - 1) {
        return EffectResult::kOk;    
    }
    int amount = 2;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            amount = db[0];
        }
    }
    ctx->ws.preemptive_level[owner] += amount;
    return EffectResult::kOk;
}

 
void k271_on_hp_exhausted(BattleContext* c, int owner, const BattleEvent& ev) {
    if (!c || !g_core || !g_core->heal_amount) {
        return;
    }
    if (ev.target != owner) {
        return;
    }
    const auto entry = c->plugin_storage.find(kEntryKeyBase + owner);
    if (entry == c->plugin_storage.end() ||
        any_int_or(entry->second) != c->roundCount) {
        return;    
    }
    if (!onstage_has_soul_mark(c, owner, kMarkId)) {
        return;
    }
    (void)g_core->heal_amount(c, owner, 1);
}

 
EffectResult k271_347_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kEntryKeyBase + owner] = ctx->roundCount;
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_HP_EXHAUSTED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            k271_on_hp_exhausted(c, owner, ev);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k271_347_enter,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k271_347_round_end),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k271_347_move_right)});
