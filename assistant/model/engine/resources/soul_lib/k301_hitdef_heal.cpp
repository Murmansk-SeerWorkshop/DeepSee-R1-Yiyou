 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1052;
constexpr int kHitFlagKeyBase = 990801000;    
constexpr int kWiredKeyBase = 990802000;      

 
void k301_read_row(BattleContext* ctx, int owner, int& boost, int& denom) {
    boost = 1;
    denom = 4;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot < 0 || slot > 5) {
        return;
    }
    const auto& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    if (db.size() > 0 && db[0] > 0) {
        boost = db[0];
    }
    if (db.size() > 1 && db[1] > 0) {
        denom = db[1];
    }
}

 
EffectResult k301_1052_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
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
            if (!c || !g_core || !g_core->stat_change) {
                return;
            }
            if (ev.target != owner || ev.actor == owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            int boost = 1;
            int denom = 4;
            k301_read_row(c, owner, boost, denom);
            c->plugin_storage[kHitFlagKeyBase + owner] = 1;    
            (void)g_core->stat_change(c, owner,  2, boost);    
            (void)g_core->stat_change(c, owner,  3, boost);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k301_1052_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const int key = kHitFlagKeyBase + owner;
    const bool hit = ctx->plugin_storage.count(key) > 0;
    ctx->plugin_storage.erase(key);    
    if (hit) {
        return EffectResult::kOk;    
    }
    int boost = 1;
    int denom = 4;
    k301_read_row(ctx, owner, boost, denom);
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (self.hp > 0 && max_hp > 0) {
        (void)g_core->heal_amount(ctx, owner, max_hp / denom);
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k301_1052_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k301_1052_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
