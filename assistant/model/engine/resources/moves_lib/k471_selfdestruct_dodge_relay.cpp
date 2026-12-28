 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1416AuditBase = 1014160000;    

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

 
 
 
EffectResult k471_1416_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int pct = args.int_args[1];
    const int start = args.int_args[2];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
        return EffectResult::kOk;    
    }
    ctx->ws.dodge_rate[owner] = pct / 100.0f;
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, owner, 6),
                          storage_int_local(ctx, audit_key_of(k1416AuditBase, owner, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, owner, 7), pct);
    return EffectResult::kOk;
}

 
 
void k471_1416_on_enter(BattleContext* c, const BattleEvent& ev, int owner, int rounds,
                        int pct) {
    if (!c || ev.actor != owner) {
        return;    
    }
    const int pending_key = audit_key_of(k1416AuditBase, owner, 10);
    if (storage_int_local(c, pending_key, 0) != 1) {
        return;    
    }
    const int watcher_id = storage_int_local(c, audit_key_of(k1416AuditBase, owner, 11));
    if (watcher_id > 0) {
        c->event_center_.remove_watcher(watcher_id);    
    }
    set_storage_int_local(c, pending_key, 0);
    set_storage_int_local(c, audit_key_of(k1416AuditBase, owner, 4), 2);
    set_storage_int_local(c, audit_key_of(k1416AuditBase, owner, 5), c->roundCount);

     
    c->ws.dodge_rate[owner] = pct / 100.0f;
    set_storage_int_local(c, audit_key_of(k1416AuditBase, owner, 6),
                          storage_int_local(c, audit_key_of(k1416AuditBase, owner, 6)) + 1);
    set_storage_int_local(c, audit_key_of(k1416AuditBase, owner, 7), pct);
     
     
     
    const int remaining = rounds - (ev.switch_cause == int(SwitchCause::DEATH) ? 0 : 1);
    if (remaining > 0) {
        const int start = c->roundCount + 1;
        register_next_rounds_effect(c, State::BATTLE_ROUND_START, owner,
                                     1416, remaining, {owner, pct, start},
                                    &k471_1416_dodge_tick);
    }
}

 
 
 
EffectResult effect_1416_selfdestruct_dodge_relay(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1416, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1416, args,
                     "1416 布局=[owner,target,分母,回合,%]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int rounds = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1416,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && rounds > 0 && pct >= 0 && pct <= 100, 1416, args,
                     "需要 分母>0（1/{0} 才有定义）、回合>0、%∈[0,100]（0%=关闸档在位消费）");

    const int slot = ctx->on_stage[self];
    ElfPet& me = ctx->seerRobot[self].elfPets[slot];

     
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 0), denom);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 1), rounds);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 2), pct);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 3),
                          storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 3)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 4), 0);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 5), -1);
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 6), 0);
    if (!g_core) {
        return EffectResult::kOk;
    }
    if (me.hp <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 9), 3);
        return EffectResult::kOk;
    }

     
     
     
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 8),
                          max_hp_of(ctx, self) / denom);
    const int old_watcher = storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 11));
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);    
    }
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 10), 1);
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, self, ctx->roundCount,
         0,  false,
        [self, rounds, pct](BattleContext* c, const BattleEvent& ev) {
            k471_1416_on_enter(c, ev, self, rounds, pct);
        },
        WatcherScope::TEAM);    
    set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 11), watcher_id);

     
     
    const int damage = max_hp_of(ctx, self) / denom;
    me.hp = 0;    
    if (g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, damage, DamageKind::PERCENT_VALUE, self);
    } else {
        set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 9), 1);
    }
    if (g_core->defeat_pet) {
        (void)g_core->defeat_pet(ctx, self, slot,  1 - self,
                                 DefeatCause::HP_CONSUME);    
    } else {
        set_storage_int_local(ctx, audit_key_of(k1416AuditBase, self, 9), 2);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1416, effect_1416_selfdestruct_dodge_relay)
