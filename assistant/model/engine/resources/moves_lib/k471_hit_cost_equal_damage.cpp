 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k2231AuditBase = 1022310000;    

 
 
constexpr int k2231WatcherIdKey = 990223101;   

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

 
 
 
void k471_on_attack_hit(BattleContext* c, const BattleEvent& ev, int self, int denom,
                        int armed_round) {
    if (!c) {
        return;
    }
    if (ev.actor != self || !executed_skill_is_attack(c, self)) {
        return;
    }
     
    if (c->roundCount <= armed_round) {
        return;
    }
    ElfPet& armed = c->getPet(self);
    if (armed.hp <= 0) {
        return;    
    }

     
    const int cost = armed.hp / denom;
    set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 2), c->roundCount);
    set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 3),
                          storage_int_local(c, audit_key_of(k2231AuditBase, self, 3)) + 1);
    set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 4), cost);
    if (cost <= 0) {
         
        set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 5), 0);
        set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 6), 0);
        set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 7), 1);
        return;
    }
    set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 7), 0);
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 9), 1);
        return;
    }
    armed.hp -= cost;    
    set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 5), cost);
    set_storage_int_local(c, audit_key_of(k2231AuditBase, self, 6), cost);
    (void)g_core->deal_pink_damage(c,  1 - self, cost, DamageKind::PERCENT_VALUE, self);
}

 
 
EffectResult effect_2231_hit_cost_equal_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2231, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2231, args,
                     "2231 布局=[owner,target,回合,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2231,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 2231, args,
                     "需要 回合>0、分母>0（1/{1} 才有定义；0 回合=无窗不武装）");
    if (!g_core) {
        return EffectResult::kOk;
    }

    const int armed_round = ctx->roundCount;
    ElfPet& pet = ctx->getPet(self);

     
    const int old_watcher = pet_storage_int(pet, k2231WatcherIdKey);
     
    if (old_watcher > 0 && rounds > 1) {
        ctx->event_center_.remove_watcher(old_watcher);
    }

     
    set_storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 1), denom);
    set_storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 8)) + 1);
    set_storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 2), -1);    
    set_storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 3), 0);
    set_storage_int_local(ctx, audit_key_of(k2231AuditBase, self, 7), 0);

     
     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, self, armed_round,
         rounds + 1,  false,
        [self, denom, armed_round](BattleContext* c, const BattleEvent& ev) {
            k471_on_attack_hit(c, ev, self, denom, armed_round);
        },
        WatcherScope::ON_STAGE,
         ctx->watcher_valid_id[self]);    
    pet.on_stage_storage[k2231WatcherIdKey] = watcher_id;
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(2231, effect_2231_hit_cost_equal_damage)
