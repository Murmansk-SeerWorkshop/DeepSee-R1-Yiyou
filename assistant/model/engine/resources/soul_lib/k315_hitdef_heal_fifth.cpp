 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 672;
constexpr int kWiredKeyBase = 990815000;    

 
EffectResult k315_672_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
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
    int denom = 5;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 5 && db[5] > 0) {
            denom = db[5];
        }
    }
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp > 0) {
        (void)g_core->heal_amount(ctx, owner, max_hp / denom);
    }
    return EffectResult::kOk;
}

 
EffectResult k315_672_arm(BattleContext* ctx, const SoulNodeArgs& a) {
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
            (void)g_core->stat_change(c, owner,  2,  1);
            (void)g_core->stat_change(c, owner,  3,  1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k315_672_arm,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k315_672_round_end,
                         false,  false, SoulScope::STAGE,
                         false)});
