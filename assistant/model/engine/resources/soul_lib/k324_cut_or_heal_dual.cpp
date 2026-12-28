 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 653;
constexpr int kWiredKeyBase = 990824000;    

 
void k324_read_row(BattleContext* ctx, int owner, int& denom, int& heal) {
    denom = 3;
    heal = 200;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 1 && db[1] > 0) {
        denom = db[1];
    }
    if (db.size() > 4 && db[4] > 0) {
        heal = db[4];
    }
}

 
EffectResult k324_653_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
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
            if (!c || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
                return;
            }
            if (ev.actor != owner) {
                return;
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int denom = 3;
            int heal = 200;
            k324_read_row(c, owner, denom, heal);
            if (!ev.used_attribute) {
                 
                const int opp = 1 - owner;
                ElfPet& foe = c->getPet(opp);
                if (foe.hp <= 0 || denom <= 0) {
                    return;
                }
                int dmg = foe.hp / denom;
                if (dmg <= 0) {
                    dmg = 1;    
                }
                (void)g_core->deal_pink_damage(c, opp, dmg, DamageKind::FIXED, owner);
            } else if (heal > 0) {
                (void)g_core->heal_amount(c, owner, heal);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k324_653_arm,
                         false,  true)});
