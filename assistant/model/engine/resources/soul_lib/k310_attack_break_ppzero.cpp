 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 830;
constexpr int kWiredKeyBase = 990810000;    

 
int k310_read_count(BattleContext* ctx, int owner) {
    int count = 1;
    const int slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (slot >= 0 && slot <= 5) {
        const auto& db =
            ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
        if (db.size() > 0 && db[0] > 0) {
            count = db[0];
        }
    }
    return count;
}

 
EffectResult k310_830_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->break_round_effects) {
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
            if (!c || !g_core || !g_core->break_round_effects) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            (void)g_core->break_round_effects(c, 1 - owner);
        },
        WatcherScope::TEAM);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (!(ev.target == 1 - owner && ev.actor == owner)) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            const int opp = 1 - owner;
            ElfPet& foe = c->getPet(opp);
            std::vector<ChanceOption> pp_slots;
            for (int i = 0; i < 5; ++i) {
                if (foe.skills[i].pp > 0) {
                    pp_slots.push_back({i, 1});
                }
            }
            int count = k310_read_count(c, owner);
            while (count-- > 0 && !pp_slots.empty()) {
                const int slot = choose_soul_slot(*c, kMarkId, 0, owner, opp, pp_slots);
                (void)g_core->pp_zero_slot(c, opp, slot, owner);
                pp_slots.erase(std::ranges::find(pp_slots, slot, &ChanceOption::id));
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k310_830_arm,
                         false,  true)});
