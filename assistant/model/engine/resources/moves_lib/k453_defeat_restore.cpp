 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
constexpr int k453RestoreCountKey = 990245601;   
constexpr int k453RestoreSlotKey  = 990245602;   
constexpr int k453WatcherIdKey    = 990245603;   

int k453_stor(const ElfPet& pet, int key) {
    const auto it = pet.on_stage_storage.find(key);
    return it == pet.on_stage_storage.end() ? 0 : any_int_or(it->second);
}

 
 
 
EffectResult effect_2456_defeat_full_restore(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2456, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2456, args,
                     "2456 布局=[owner,target,次数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int times = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2456, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(times > 0, 2456, args, "需要 次数 > 0（N=0 不武装）");
    if (!g_core) {
        return EffectResult::kOk;
    }

    const int armed_slot = ctx->on_stage[owner];
    ElfPet& pet = ctx->getPet(owner);
    pet.on_stage_storage[k453RestoreCountKey] = times;
    pet.on_stage_storage[k453RestoreSlotKey] = armed_slot;

     
    const int old_watcher = k453_stor(pet, k453WatcherIdKey);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }

     
     
    auto on_defeated = [owner](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.type != EventType::EVENT_OPPONENT_DEFEATED) {
            return;
        }
        if (ev.actor != owner || ev.target != 1 - owner) {
            return;
        }
        ElfPet& armed = c->getPet(owner);
         
         
         
         
         
        if (armed.hp <= 0) {
            return;
        }
         
        const int slot_key = k453_stor(armed, k453RestoreSlotKey);
        if (slot_key < 0 || slot_key > 5 || c->on_stage[owner] != slot_key) {
            return;
        }
        const int remaining = k453_stor(armed, k453RestoreCountKey);
        if (remaining <= 0) {
            return;    
        }

         
        if (g_core && g_core->heal_amount) {
            const int deficit = max_hp_of(c, owner) - armed.hp;
            if (deficit > 0) {
                (void)g_core->heal_amount(c, owner, deficit);
            }
        }
         
        if (g_core && g_core->pp_restore) {
            (void)g_core->pp_restore(c, owner,  999,  false);
        }

         
        armed.on_stage_storage[k453RestoreCountKey] = remaining - 1;
    };

    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, owner, ctx->roundCount,
         0,  false, std::move(on_defeated),
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[owner]);    
    pet.on_stage_storage[k453WatcherIdKey] = watcher_id;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2456, effect_2456_defeat_full_restore)
