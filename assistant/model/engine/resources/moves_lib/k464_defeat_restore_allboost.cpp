 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
 
 
 
 
 
 
constexpr int k2166AuditBase = 1021660000;

 
 
constexpr int k2166WatcherIdKey = 990216601;   
constexpr int k2166ArmedSlotKey = 990216602;   

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

int pet_storage_int(const ElfPet& pet, int key, int def = 0) {
    const auto it = pet.on_stage_storage.find(key);
    return it == pet.on_stage_storage.end() ? def : any_int_or(it->second, def);
}

 
 
EffectResult effect_2166_defeat_restore_allboost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2166, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2166, args,
                     "2166 布局=[owner,target,分母,全属性+量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    const int boost = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     2166, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 2166, args, "需要 分母 {0} > 0（1/{0} 才有定义）");
    EFFECT_ARG_GUARD(boost >= 0, 2166, args,
                     "需要 全属性+量 {1} >= 0（显式 0 = 关闸档：只回血不增益，在位即消费不拒）");
    if (!g_core) {
        return EffectResult::kOk;
    }

    const int armed_slot = ctx->on_stage[owner];
    ElfPet& pet = ctx->getPet(owner);

     
    const int old_watcher = pet_storage_int(pet, k2166WatcherIdKey);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    pet.on_stage_storage[k2166ArmedSlotKey] = armed_slot;

     
     
    auto on_defeated = [owner, denom, boost](BattleContext* c, const BattleEvent& ev) {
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
         
        const int slot_key = pet_storage_int(armed, k2166ArmedSlotKey, -1);
        if (slot_key < 0 || slot_key > 5 || c->on_stage[owner] != slot_key) {
            return;
        }

         
         
        const int healed = denom > 0 ? heal_max_hp_fraction(c, owner, denom) : 0;
         
        if (boost != 0) {
            all_stats_up(c, owner, boost);
        }

         
        set_storage_int_local(c, audit_key_of(k2166AuditBase, owner, 0),
                              storage_int_local(c, audit_key_of(k2166AuditBase, owner, 0)) + 1);
        set_storage_int_local(c, audit_key_of(k2166AuditBase, owner, 1), healed);
        set_storage_int_local(c, audit_key_of(k2166AuditBase, owner, 2), boost);
    };

     
     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, owner, ctx->roundCount,
         1,  false, std::move(on_defeated),
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[owner]);    
    pet.on_stage_storage[k2166WatcherIdKey] = watcher_id;
    set_storage_int_local(ctx, audit_key_of(k2166AuditBase, owner, 3), 1);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2166, effect_2166_defeat_restore_allboost)
