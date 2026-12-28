 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 711;
constexpr int kCurKeyBase = 990841000;      
constexpr int kLastKeyBase = 990842000;     
constexpr int kWiredKeyBase = 990843000;    

 
bool is_attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 
void k341_read_row(BattleContext* ctx, int owner, int& pct, int& heal) {
    pct = 50;
    heal = 200;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        pct = db[0];
    }
    if (db.size() > 2 && db[2] > 0) {
        heal = db[2];
    }
}

 
EffectResult k341_711_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int cur_key = kCurKeyBase + owner;
    ctx->plugin_storage[kLastKeyBase + owner] =
        any_int_or(ctx->plugin_storage[cur_key], 0);
    ctx->plugin_storage.erase(cur_key);    
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    int pct = 50;
    int heal = 200;
    k341_read_row(ctx, owner, pct, heal);
    if (heal > 0) {
        (void)g_core->heal_amount(ctx, owner, heal);
    }
    return EffectResult::kOk;
}

 
EffectResult k341_711_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (ev.target != owner || ev.actor < 0 || ev.actor > 1 ||
                ev.actor == owner || ev.amount <= 0) {
                return;
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId) ||
                !is_attack_damage_event(ev)) {
                return;
            }
            const int cur_key = kCurKeyBase + owner;
            c->plugin_storage[cur_key] =
                any_int_or(c->plugin_storage[cur_key], 0) + ev.amount;
        },
        WatcherScope::TEAM);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->fixed_damage) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int pct = 50;
            int heal = 200;
            k341_read_row(c, owner, pct, heal);
            const int last = any_int_or(c->plugin_storage[kLastKeyBase + owner], 0);
            const int rider = last * pct / 100;
            if (rider > 0) {
                (void)g_core->fixed_damage(c, 1 - owner, rider);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k341_711_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k341_711_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
