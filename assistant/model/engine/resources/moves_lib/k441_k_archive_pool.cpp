 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1250AuditBase = 1012500000;    
constexpr int k2233AuditBase = 1022330000;
constexpr int k1629AuditBase = 1016290000;
constexpr int k941AuditBase  = 1009410000;
constexpr int k2100AuditBase = 1021000000;

inline int audit_key(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

void bump_use_count(BattleContext* ctx, int base, int owner) {
    set_storage_int_local(ctx, audit_key(base, owner, 8),
                          storage_int_local(ctx, audit_key(base, owner, 8), 0) + 1);
}

 
 
EffectResult k441_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 
 
int count_active_anomaly_kinds(BattleContext* ctx, int target) {
    int kinds = 0;
    if (g_core && g_core->has_active_anomaly) {
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (g_core->has_active_anomaly(ctx, target, id)) {
                ++kinds;
            }
        }
    }
    return kinds;
}

 
int k441_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

 
 
 
 
 
 
EffectResult effect_1250_boost_lost_must_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1250, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1250, args,
                     "1250 布局=[owner,opp,rounds]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1250, args, "需要 owner ∈ {0,1}");
    if (rounds <= 0) {
         
        set_storage_int_local(ctx, audit_key(k1250AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1250AuditBase, owner, 0), rounds);
    set_storage_int_local(ctx, audit_key(k1250AuditBase, owner, 1), 0);    
    set_storage_int_local(ctx, audit_key(k1250AuditBase, owner, 2), 0);    
    const int start = ctx->round_effect_start_round(owner, rounds,
                                                    EffectWindowKind::InRounds);
    const int expire = start + rounds;
     
    const int duration = (start - ctx->roundCount) + rounds;
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, owner, ctx->roundCount, duration,
         false,
        [owner, start, expire](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
             
            if (ev.target != owner || ev.stat_loss_kind < 0 || ev.amount <= 0) {
                return;
            }
            set_storage_int_local(c, audit_key(k1250AuditBase, owner, 1),
                                  storage_int_local(c, audit_key(k1250AuditBase, owner, 1), 0) + 1);
             
             
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, owner, 1250,
                                         1, std::vector<int>{owner, 1 - owner},
                                        &k441_must_crit_tick);
            set_storage_int_local(c, audit_key(k1250AuditBase, owner, 2),
                                  storage_int_local(c, audit_key(k1250AuditBase, owner, 2), 0) + 1);
        },
        WatcherScope::TEAM);
    bump_use_count(ctx, k1250AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1250AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_2233_opp_skill_anomaly_pink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2233, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 2233, args,
                     "2233 布局=[owner,opp,rounds,per,dmg]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int per = args.int_args[3];
    const int dmg = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2233, args, "需要 owner/opp ∈ {0,1}");
    if (rounds <= 0 || per <= 0 || dmg <= 0) {
         
        set_storage_int_local(ctx, audit_key(k2233AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k2233AuditBase, owner, 0), rounds);
    set_storage_int_local(ctx, audit_key(k2233AuditBase, owner, 1), per);
    set_storage_int_local(ctx, audit_key(k2233AuditBase, owner, 2), dmg);
    if (!g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, audit_key(k2233AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount, rounds,  false,
        [owner, opp, per, dmg](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            if (ev.actor != opp) {
                return;    
            }
             
            if (c->getPet(opp).hp <= 0) {
                set_storage_int_local(c, audit_key(k2233AuditBase, owner, 9), 2);
                return;
            }
            const int kinds = count_active_anomaly_kinds(c, opp);
            const int units = kinds / per;    
            const int pink = units * dmg;
            set_storage_int_local(c, audit_key(k2233AuditBase, owner, 4), kinds);
            set_storage_int_local(c, audit_key(k2233AuditBase, owner, 5), pink);
            if (pink > 0) {
                (void)g_core->deal_pink_damage(c, opp, pink, DamageKind::FIXED, owner);
            }
            set_storage_int_local(c, audit_key(k2233AuditBase, owner, 3),
                                  storage_int_local(c, audit_key(k2233AuditBase, owner, 3), 0) + 1);
        },
        WatcherScope::TEAM);
    bump_use_count(ctx, k2233AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k2233AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
EffectResult effect_1629_speed_gate_priority(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1629, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1629, args,
                     "1629 布局=[owner,opp,subject,dir,threshold,prio]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int subject = args.int_args[2];
    const int dir = args.int_args[3];
    const int threshold = args.int_args[4];
    const int prio = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1629, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(subject == 0 || subject == 1, 1629, args, "需要 {0}主体 ∈ {0,1}");
    if (dir != 0 && dir != 1) {
        set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 9), 1);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 0), subject);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 1), dir);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 2), threshold);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 3), prio);

    const int target_side = (subject == 1) ? opp : owner;
    const int speed = ctx->getPet(target_side).numericalBase[NumericalPropertyIndex::SPEED];
     
    const bool gate_open = (dir == 0) ? (speed > threshold) : (speed < threshold);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 4), gate_open ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 5), speed);
    if (!gate_open || prio == 0) {
         
        if (!gate_open) {
            set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 9), 1);
        }
        bump_use_count(ctx, k1629AuditBase, owner);
        return EffectResult::kOk;
    }
     
     
    const int start = register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT,
                                                  owner, 1629,  1,
                                                  std::vector<int>{owner, opp, prio},
                                                  &effect_move_right_priority_bonus);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 6), start);
    bump_use_count(ctx, k1629AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k1629AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_941_hp_pct_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 941, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 941, args,
                     "941 布局=[owner,opp,code]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int code = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     941, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(code), 941, args, "需要 {0}=合法异常码");
    if (!g_core || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 9), 3);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 9), 2);
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 0), code);
    set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 3), 0);    
    const ElfPet& me = ctx->getPet(owner);
    const int max_hp = k441_max_hp(me);
     
    const int pct = (max_hp > 0) ? (me.hp * 100 / max_hp) : 0;
    set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 1), pct);
    const ApplyAnomalyResult res = g_core->apply_anomaly_checked(
        ctx, opp, code, random_anomaly_duration(), owner, pct, ChanceSource::Skill);
    set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 2), static_cast<int>(res));
    if (res == ApplyAnomalyResult::SUCCESS || res == ApplyAnomalyResult::REPLACED_EXISTING
        || res == ApplyAnomalyResult::DURATION_EXTENDED
        || res == ApplyAnomalyResult::CONVERTED) {
        set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 3),
                              storage_int_local(ctx, audit_key(k941AuditBase, owner, 3), 0) + 1);
    }
    bump_use_count(ctx, k941AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k941AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult effect_2100_shield_gate_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2100, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 1, 2100, args,
                     "2100 布局=[owner,target]（零行参）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 2100, args, "需要 owner ∈ {0,1}");
    set_storage_int_local(ctx, audit_key(k2100AuditBase, owner, 0), 0);    
    set_storage_int_local(ctx, audit_key(k2100AuditBase, owner, 2), 0);    
    const int shield = ctx->getPet(owner).shield_bank_.total();
    set_storage_int_local(ctx, audit_key(k2100AuditBase, owner, 0), shield > 0 ? 1 : 0);
    set_storage_int_local(ctx, audit_key(k2100AuditBase, owner, 1), shield);
    if (shield > 0) {
        amp_extra(ctx, owner, 100);
        set_storage_int_local(ctx, audit_key(k2100AuditBase, owner, 2),
                              storage_int_local(ctx, audit_key(k2100AuditBase, owner, 2), 0) + 1);
    }
    bump_use_count(ctx, k2100AuditBase, owner);
    set_storage_int_local(ctx, audit_key(k2100AuditBase, owner, 9), 0);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1250, effect_1250_boost_lost_must_crit)
SKILL_EFFECT(2233, effect_2233_opp_skill_anomaly_pink)
SKILL_EFFECT(1629, effect_1629_speed_gate_priority)
SKILL_EFFECT(941, effect_941_hp_pct_anomaly)
SKILL_EFFECT(2100, effect_2100_shield_gate_double)
