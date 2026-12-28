 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 813;
constexpr int kShieldSource = 813;             
constexpr int kWiredKeyBase = 990813000;       
constexpr int kClearedRoundBase = 990813100;   
constexpr int kShieldFallback = 300;           
constexpr int kBreakFallback = 300;            

 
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

 
EffectResult k360_813_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(wired)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(wired, 1);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.amount <= 0) {
                return;
            }
            if (ev.stat_loss_kind != 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            c->plugin_storage[kClearedRoundBase + owner] = c->roundCount;
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->fixed_damage) {
                return;
            }
             
             
            if (ev.target != owner || ev.actor < 0 || ev.actor > 1 ||
                ev.actor == owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
             
            if (c->getPet(owner).shield_bank_.quantity_of(kShieldSource) > 0) {
                return;
            }
            int slot = c->find_pet_with_soulmark(owner, kMarkId);
            if (slot < 0 || slot > 5) {
                return;
            }
            const auto& db =
                c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
            int dmg = kBreakFallback;
            if (db.size() > 1 && db[1] > 0) {
                dmg = db[1];
            }
            const ElfPet& foe = c->getPet(ev.actor);
            if (foe.hp <= 0 || dmg <= 0) {
                return;
            }
            (void)g_core->fixed_damage(c, ev.actor, dmg);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k360_813_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kClearedRoundBase + owner);
    if (it == ctx->plugin_storage.end() ||
        any_int_or(it->second, -1) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[kClearedRoundBase + owner] = -1;    
    const HostRow row = host_row(ctx, a, kMarkId);
    const int shield = db_at(row, 0, kShieldFallback);
    if (shield <= 0) {
        return EffectResult::kOk;
    }
    ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority, shield,
                                        kShieldSource,  0);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k360_813_arm,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k360_813_round_end,
                         false,  false, SoulScope::STAGE,
                         true)});
