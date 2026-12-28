 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 371;
constexpr int kWiredKeyBase = 990814000;    

 
void k314_read_row(BattleContext* ctx, int owner, int& pct, int& percent) {
    pct = 50;
    percent = 33;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1) {
        pct = db[1];
    }
    if (db.size() > 2 && db[2] > 0) {
        percent = db[2];
    }
}

 
EffectResult k314_371_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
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
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->deal_pink_damage) {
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
            const int opp = 1 - owner;
            ElfPet& foe = c->getPet(opp);
            if (foe.hp <= 0) {
                return;    
            }
            int pct = 50;
            int percent = 33;
            k314_read_row(c, owner, pct, percent);
            if (pct <= 0 || !roll_soul_percent(*c, kMarkId, 0, owner, opp, pct)) {
                return;    
            }
            int dmg = foe.hp * percent / 100;
            if (dmg <= 0) {
                return;
            }
            (void)g_core->deal_pink_damage(c, opp, dmg, DamageKind::FIXED, owner);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k314_371_arm,
                         false,  true)});
