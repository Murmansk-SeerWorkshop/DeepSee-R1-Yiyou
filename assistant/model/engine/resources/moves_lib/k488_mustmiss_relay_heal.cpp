 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1125AuditBase = 1011250000;    
constexpr int k618AuditBase = 1006180000;     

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

 

 
 
EffectResult k488_1125_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = 1.0f;    
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 3),
                          storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 3)) + 1);
    return EffectResult::kOk;
}

 
 
 
EffectResult k488_1125_seal_grant_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int seal_rounds = args.int_args[2];
    const int start = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || seal_rounds <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->seal_skill) {
        set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    (void)g_core->seal_skill(ctx,  self,  opp,  1125,
                              true,  false,
                              0,  seal_rounds,
                              false,  -1,
                             EffectScope::ON_STAGE,  false,
                              100,  false);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 7), ctx->roundCount);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1125_must_miss_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1125, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1125, args,
                     "1125 布局=[owner,target,回合,封属回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int seal_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1125,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && seal_rounds > 0, 1125, args, "需要 回合>0 且 封属回合>0");

     
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 1), seal_rounds);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 2),
                          storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 2)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 4), 0);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 6), 0);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 8), 0);

     
     
    (void)k488_1125_dodge_tick(ctx, EffectArgs(std::vector<int>{self, rounds}));
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1125, rounds,
                          {self, rounds}, &k488_1125_dodge_tick);

     
     
     
     
    if (!g_core || !g_core->seal_skill) {
        set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 5), -1);
    set_storage_int_local(ctx, audit_key_of(k1125AuditBase, self, 7), -1);
    const int cast_round = ctx->roundCount;
    (void)ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, self, cast_round,  rounds,  false,
        [self, opp, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->seal_skill || ev.target != self) {
                return;
            }
            const int attacker = ev.actor;
            if (attacker < 0 || attacker > 1 || attacker == self) {
                return;
            }
             
             
            if (!executed_skill_is_attack(c, attacker)) {
                return;
            }
            set_storage_int_local(c, audit_key_of(k1125AuditBase, self, 4),
                                  storage_int_local(c, audit_key_of(k1125AuditBase, self, 4)) + 1);
            set_storage_int_local(c, audit_key_of(k1125AuditBase, self, 5), c->roundCount);
             
             
            const int start = c->roundCount + 1;
            set_storage_int_local(c, audit_key_of(k1125AuditBase, self, 8),
                                  storage_int_local(c, audit_key_of(k1125AuditBase, self, 8)) + 1);
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, self,
                                         1125,  1,
                                        {self, opp, seal_rounds, start},
                                        &k488_1125_seal_grant_tick);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    return EffectResult::kOk;
}

 

 
 
 
EffectResult k488_618_heal_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int points = args.int_args[1];
    const int start = args.int_args[2];
    if (owner < 0 || owner > 1 || points <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
     
    const int before = ctx->getPet(owner).hp;
    (void)g_core->heal_amount(ctx, owner, points);
    const int healed = ctx->getPet(owner).hp - before;
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, owner, 5),
                          storage_int_local(ctx, audit_key_of(k618AuditBase, owner, 5)) + 1);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, owner, 6),
                          storage_int_local(ctx, audit_key_of(k618AuditBase, owner, 6)) + healed);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, owner, 8), ctx->roundCount);
    return EffectResult::kOk;
}

 
 
void k488_618_on_enter(BattleContext* c, const BattleEvent& ev, int owner, int rounds,
                       int points) {
    if (!c || ev.actor != owner) {
        return;    
    }
    const int pending_key = audit_key_of(k618AuditBase, owner, 10);
    if (storage_int_local(c, pending_key, 0) != 1) {
        return;    
    }
    const int watcher_id = storage_int_local(c, audit_key_of(k618AuditBase, owner, 11));
    if (watcher_id > 0) {
        c->event_center_.remove_watcher(watcher_id);    
    }
    set_storage_int_local(c, pending_key, 0);
    set_storage_int_local(c, audit_key_of(k618AuditBase, owner, 3), 2);
    set_storage_int_local(c, audit_key_of(k618AuditBase, owner, 4), c->roundCount);

     
     
    const int start = c->roundCount + 1;
    register_next_rounds_effect(c, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS, owner,
                                 618, rounds, {owner, points, start},
                                &k488_618_heal_tick);
}

 
 
EffectResult effect_618_selfdestruct_heal_relay(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 618, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 618, args,
                     "618 布局=[owner,target,回合,点数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 618,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && points > 0, 618, args, "需要 回合>0 且 点数>0");

    const int slot = ctx->on_stage[self];
    ElfPet& me = ctx->seerRobot[self].elfPets[slot];

     
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 1), points);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 2),
                          storage_int_local(ctx, audit_key_of(k618AuditBase, self, 2)) + 1);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 3), 0);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 4), -1);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 5), 0);
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 6), 0);
    if (!g_core) {
        return EffectResult::kOk;
    }
    if (me.hp <= 0) {
         
        set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 7), 2);
        return EffectResult::kOk;
    }

     
     
     
    const int old_watcher = storage_int_local(ctx, audit_key_of(k618AuditBase, self, 11));
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);    
    }
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 10), 1);
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, self, ctx->roundCount,
         0,  false,
        [self, rounds, points](BattleContext* c, const BattleEvent& ev) {
            k488_618_on_enter(c, ev, self, rounds, points);
        },
        WatcherScope::TEAM);    
    set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 11), watcher_id);

     
     
    me.hp = 0;    
    if (g_core->defeat_pet) {
        (void)g_core->defeat_pet(ctx, self, slot,  1 - self,
                                 DefeatCause::HP_CONSUME);    
    } else {
        set_storage_int_local(ctx, audit_key_of(k618AuditBase, self, 7), 1);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1125, effect_1125_must_miss_window)
SKILL_EFFECT(618, effect_618_selfdestruct_heal_relay)
