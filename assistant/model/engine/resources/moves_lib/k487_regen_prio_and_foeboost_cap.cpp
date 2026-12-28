 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k953AuditBase = 1009530000;    
constexpr int k798AuditBase = 1007980100;    

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int get_audit(const BattleContext* ctx, int base, int owner, int slot, int def = 0) {
    const auto it = ctx->plugin_storage.find(audit_key_of(base, owner, slot));
    return it == ctx->plugin_storage.end() ? def : any_int_or(it->second, def);
}

void set_audit(BattleContext* ctx, int base, int owner, int slot, int value) {
    ctx->plugin_storage[audit_key_of(base, owner, slot)] = value;
}

void add_audit(BattleContext* ctx, int base, int owner, int slot, int delta) {
    set_audit(ctx, base, owner, slot, get_audit(ctx, base, owner, slot) + delta);
}

 
 
bool k487_has_boost(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

int k487_boost_slot_count(const BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

 
 
 

 
 
 
 
EffectResult k487_953_regen_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[2];
    const int start = args.int_args[3];
    const int rounds = args.int_args[4];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundCount < start || ctx->roundCount >= start + rounds) {
        return EffectResult::kOk;    
    }
    set_audit(ctx, k953AuditBase, self, 12, ctx->roundCount);
    if (ctx->getPet(self).hp <= 0) {
        return EffectResult::kOk;    
    }
     
    if (denom <= 0) {
        set_audit(ctx, k953AuditBase, self, 15, 2);
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->heal_amount) {
        set_audit(ctx, k953AuditBase, self, 15, 1);
        return EffectResult::kOk;
    }
    const int hp_before = ctx->getPet(self).hp;
    g_core->heal_amount(ctx, self, max_hp_of(ctx, self) / denom);
    const int actual = ctx->getPet(self).hp - hp_before;
    set_audit(ctx, k953AuditBase, self, 10,
              get_audit(ctx, k953AuditBase, self, 10) + 1);
    set_audit(ctx, k953AuditBase, self, 11, actual);
    set_audit(ctx, k953AuditBase, self, 13, hp_before);
    set_audit(ctx, k953AuditBase, self, 14, ctx->getPet(self).hp);
    return EffectResult::kOk;
}

 
 
EffectResult k487_953_arm_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    if (self < 0 || self > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
     
     
     
    const int start =
        ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    (void)register_round_effect(ctx, State::BATTLE_ROUND_REDUCTION_ALL_ROUND_MINUS,
                                self,  953, rounds,
                                {self, 1 - self, denom, start, rounds},
                                &k487_953_regen_tick);
    set_audit(ctx, k953AuditBase, self, 9, start);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_953_regen_window_lowhp_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 953, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 953, args,
                     "953 布局=[owner,target,回合,分母,%,先制量]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    const int pct = args.int_args[4];
    const int prio = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 953,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    set_audit(ctx, k953AuditBase, self, 0, rounds);
    set_audit(ctx, k953AuditBase, self, 1, denom);
    set_audit(ctx, k953AuditBase, self, 2, pct);
    set_audit(ctx, k953AuditBase, self, 3, prio);
     
     
    if (rounds <= 0) {
        set_audit(ctx, k953AuditBase, self, 15, 3);
    } else {
         
         
        for (const State st :
             {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT}) {
            (void)register_round_effect(ctx, st, self,  953,  1,
                                        {self, opp, rounds, denom}, &k487_953_arm_tick);
        }
    }
     
    const bool open = ctx->getPet(self).hp * 100 < max_hp_of(ctx, self) * pct;
    set_audit(ctx, k953AuditBase, self, 4, open ? 1 : 0);
    set_audit(ctx, k953AuditBase, self, 7, ctx->roundCount);
    add_audit(ctx, k953AuditBase, self, 5, 1);
    if (!open) {
        return EffectResult::kOk;
    }
    add_audit(ctx, k953AuditBase, self, 6, 1);
    ctx->ws.preemptive_level[self] += prio;
    set_audit(ctx, k953AuditBase, self, 8, ctx->ws.preemptive_level[self]);
    return EffectResult::kOk;
}

 
 
 

 
void k487_798_cap(BattleContext* c, int bucket_owner, int self, int opp, int cap,
                  int start, int expire, int generation) {
    if (!c || bucket_owner != self) {
        return;    
    }
     
     
    if (get_audit(c, k798AuditBase, self, 10) != generation) {
        return;
    }
    DamageSnapshot& d = c->resolvedDamage;
    if (d.attackerId != opp || !d.isRed || d.final <= 0) {
        return;    
    }
    if (c->roundCount < start || c->roundCount >= expire) {
        add_audit(c, k798AuditBase, self, 13, 1);    
        return;
    }
     
     
    if (c->ws.attack_credential[opp].ignore_damage_limit) {
        add_audit(c, k798AuditBase, self, 9, 1);
        return;
    }
    set_audit(c, k798AuditBase, self, 7, d.final);
    if (d.final > cap) {
        d.final = cap;    
        set_audit(c, k798AuditBase, self, 6, c->roundCount);
        add_audit(c, k798AuditBase, self, 5, 1);
    }
    set_audit(c, k798AuditBase, self, 8, d.final);
}

 
 
EffectResult effect_798_foeboost_damage_cap(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 798, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 798, args,
                     "798 布局=[owner,target,回合,封顶]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int cap = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 798,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    set_audit(ctx, k798AuditBase, self, 0, rounds);
    set_audit(ctx, k798AuditBase, self, 1, cap);
     
     
    if (rounds < 0 || cap < 0) {
        set_audit(ctx, k798AuditBase, self, 15, 2);
        return EffectResult::kOk;
    }
     
     
    const bool gate = k487_has_boost(ctx, opp);
    set_audit(ctx, k798AuditBase, self, 2, gate ? 1 : 0);
    set_audit(ctx, k798AuditBase, self, 3, k487_boost_slot_count(ctx, opp));
    if (!gate) {
        set_audit(ctx, k798AuditBase, self, 15, 1);
        return EffectResult::kOk;
    }
     
     
    const int generation = get_audit(ctx, k798AuditBase, self, 10) + 1;
    set_audit(ctx, k798AuditBase, self, 10, generation);
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    set_audit(ctx, k798AuditBase, self, 4, start);
    set_audit(ctx, k798AuditBase, self, 12, start + rounds);
    add_audit(ctx, k798AuditBase, self, 11, 1);
    ctx->register_damage_effect(
        DamagePhase::CAP, self, DamageEffectCategory::MITIGATE,
        [self, opp, cap, start, expire = start + rounds, generation](BattleContext* c,
                                                                     int bucket_owner) {
            k487_798_cap(c, bucket_owner, self, opp, cap, start, expire, generation);
        });
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(953, effect_953_regen_window_lowhp_priority)
SKILL_EFFECT(798, effect_798_foeboost_damage_cap)
