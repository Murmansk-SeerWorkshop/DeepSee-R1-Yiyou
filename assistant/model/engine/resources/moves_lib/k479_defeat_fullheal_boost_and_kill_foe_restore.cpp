 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1436AuditBase = 1014360000;    
constexpr int k536AuditBase  = 1005360000;    

 
 
constexpr int k1436WatcherIdKey = 990143601;   
constexpr int k1436ArmedSlotKey = 990143602;   
constexpr int k536WatcherIdKey  = 990053601;
constexpr int k536ArmedSlotKey  = 990053602;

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

 
 
 
 
 
EffectResult effect_1436_defeat_fullheal_or_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1436, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1436, args,
                     "1436 布局=[owner,target,概率%,全属性+量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int boost = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1436, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct >= 0, 1436, args,
                     "需要 概率% {0} >= 0（显式 0 = 关闸档：恢复永不落地→每次击败走回退，在位即消费不拒）");
    EFFECT_ARG_GUARD(boost >= 0, 1436, args,
                     "需要 全属性+量 {1} >= 0（显式 0 = 关闸档：回退分支 no-op，在位即消费不拒）");
    if (!g_core) {
        return EffectResult::kOk;
    }

    const int armed_slot = ctx->on_stage[owner];
    ElfPet& pet = ctx->getPet(owner);

     
    const int old_watcher = pet_storage_int(pet, k1436WatcherIdKey);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    pet.on_stage_storage[k1436ArmedSlotKey] = armed_slot;

     
     
    auto on_defeated = [owner, pct, boost](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.type != EventType::EVENT_OPPONENT_DEFEATED) {
            return;
        }
        if (ev.actor != owner || ev.target != 1 - owner) {
            return;
        }
        set_storage_int_local(c, audit_key_of(k1436AuditBase, owner, 0),
                              storage_int_local(c, audit_key_of(k1436AuditBase, owner, 0)) + 1);
        ElfPet& armed = c->getPet(owner);
         
         
         
        if (armed.hp <= 0) {
            set_storage_int_local(c, audit_key_of(k1436AuditBase, owner, 5), 1);
            return;
        }
         
        const int slot_key = pet_storage_int(armed, k1436ArmedSlotKey, -1);
        if (slot_key < 0 || slot_key > 5 || c->on_stage[owner] != slot_key) {
            set_storage_int_local(c, audit_key_of(k1436AuditBase, owner, 5), 2);
            return;
        }

         
        const int rolled = roll_skill_percent(*c, 1436, 0, owner, owner, pct) ? 1 : 0;
        set_storage_int_local(c, audit_key_of(k1436AuditBase, owner, 1), rolled);

         
         
         
        const int healed = rolled ? heal_max_hp_fraction(c, owner,  1) : 0;
        set_storage_int_local(c, audit_key_of(k1436AuditBase, owner, 2), healed);

         
         
         
         
        int boosted = 0;
        if (healed <= 0) {
            if (boost != 0) {
                all_stats_up(c, owner, boost);
            }
            boosted = boost;
        }
        set_storage_int_local(c, audit_key_of(k1436AuditBase, owner, 3), boosted);
    };

     
     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, owner, ctx->roundCount,
         1,  false, std::move(on_defeated),
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[owner]);    
    pet.on_stage_storage[k1436WatcherIdKey] = watcher_id;
    set_storage_int_local(ctx, audit_key_of(k1436AuditBase, owner, 4), 1);
    set_storage_int_local(ctx, audit_key_of(k1436AuditBase, owner, 6), pct);
    set_storage_int_local(ctx, audit_key_of(k1436AuditBase, owner, 7), boost);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_536_kill_restore_foe(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 536, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 536, args,
                     "536 布局=[owner,target,回敌分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int denom = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     536, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 536, args, "需要 分母 {0} > 0（1/{0} 才有定义）");
    if (!g_core || !g_core->revive_pet) {
        return EffectResult::kOk;
    }

    const int armed_slot = ctx->on_stage[owner];
    ElfPet& pet = ctx->getPet(owner);

     
    const int old_watcher = pet_storage_int(pet, k536WatcherIdKey);
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
    pet.on_stage_storage[k536ArmedSlotKey] = armed_slot;

    auto on_defeated = [owner, denom](BattleContext* c, const BattleEvent& ev) {
        if (!c || ev.type != EventType::EVENT_OPPONENT_DEFEATED) {
            return;
        }
        if (ev.actor != owner || ev.target != 1 - owner) {
            return;
        }
        set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 0),
                              storage_int_local(c, audit_key_of(k536AuditBase, owner, 0)) + 1);
         
        ElfPet& armed = c->getPet(owner);
        if (armed.hp <= 0) {
            set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 4), 1);
            return;
        }
         
         
        const int slot_key = pet_storage_int(armed, k536ArmedSlotKey, -1);
        if (slot_key < 0 || slot_key > 5 || c->on_stage[owner] != slot_key) {
            set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 4), 2);
            return;
        }
        const int foe = 1 - owner;
        const int foe_slot = ev.slot;
        if (foe_slot < 0 || foe_slot > 5 || c->on_stage[foe] != foe_slot) {
            set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 4), 2);
            return;
        }

         
         
        const int max_hp = max_hp_of(c, foe);
        const int amount = max_hp / denom;
        if (amount <= 0) {
             
             
            set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 4), 3);
            return;
        }
        const int revived = g_core->revive_pet(c, foe, foe_slot, amount);
        set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 1), amount);
        set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 2),
                              c->seerRobot[foe].elfPets[foe_slot].hp);
        if (revived < 0) {
             
            set_storage_int_local(c, audit_key_of(k536AuditBase, owner, 4), 3);
        }
    };

    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_OPPONENT_DEFEATED, owner, ctx->roundCount,
         1,  false, std::move(on_defeated),
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[owner]);
    pet.on_stage_storage[k536WatcherIdKey] = watcher_id;
    set_storage_int_local(ctx, audit_key_of(k536AuditBase, owner, 3), 1);
    set_storage_int_local(ctx, audit_key_of(k536AuditBase, owner, 5), denom);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1436, effect_1436_defeat_fullheal_or_boost)
SKILL_EFFECT(536, effect_536_kill_restore_foe)
