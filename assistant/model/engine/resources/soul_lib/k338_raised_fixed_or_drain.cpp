 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 701;

 
void k338_read_row(BattleContext* ctx, int owner, int& per_state, int& drain) {
    per_state = 50;
    drain = 200;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        per_state = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        drain = db[1];
    }
}

 
int count_raised(BattleContext* ctx, int owner) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
EffectResult k338_701_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = 990838000 + owner;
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
            const int n = count_raised(c, owner);
            if (n <= 0) {
                return;    
            }
            int per_state = 50;
            int drain = 200;
            k338_read_row(c, owner, per_state, drain);
            (void)g_core->fixed_damage(c, 1 - owner, n * per_state);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k338_701_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ElfPet& foe = ctx->getPet(opp);
    if (foe.hp <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    if (count_raised(ctx, owner) > 0) {
        return EffectResult::kOk;    
    }
    int per_state = 50;
    int drain = 200;
    k338_read_row(ctx, owner, per_state, drain);
    (void)g_core->drain_hp_amount(ctx, owner, opp, drain);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k338_701_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k338_701_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
