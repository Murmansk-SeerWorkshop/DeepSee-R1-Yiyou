 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 707;

 
EffectResult k342_707_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    int gain = 1;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            gain = db[0];
        }
    }
    (void)g_core->stat_change(ctx, owner,  2, gain);
    (void)g_core->stat_change(ctx, owner,  3, gain);
    return EffectResult::kOk;
}

 
EffectResult k342_707_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = 990842000 + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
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
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int def_lv = c->ability_levels[owner][2];
            const int spdef_lv = c->ability_levels[owner][3];
            const int stages = def_lv + spdef_lv;
            if (stages <= 0) {
                return;    
            }
            int mult = 50;
            const int my_slot = c->find_pet_with_soulmark(owner, kMarkId);
            if (my_slot >= 0 && my_slot <= 5) {
                const auto& db =
                    c->seerRobot[owner].elfPets[my_slot]
                        .soulMark.args.owned_int_args;
                if (db.size() > 1 && db[1] > 0) {
                    mult = db[1];
                }
            }
            (void)g_core->fixed_damage(c, 1 - owner, stages * mult);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::BATTLE_ROUND_START, &k342_707_round_start,
                         false,  false, SoulScope::STAGE,
                         false),
              SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k342_707_arm,
                         false,  true)});
