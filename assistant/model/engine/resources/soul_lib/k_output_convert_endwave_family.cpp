 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1460 = 1460;
constexpr int kMark1463 = 1463;
constexpr int kMark1464 = 1464;

constexpr int kOwnerStride = 16;        
constexpr int kBattleStatSlots = 5;     

 
constexpr int k1460Base = 1014600000;
constexpr int k1460ClearStamp = 0;    
constexpr int k1460CompStamp = 1;     
constexpr int k1460Wired = 2;         
constexpr int k1460PetrifyAudit = 3;  
constexpr int k1460PetrifyLand = 4;   

constexpr int k1463Base = 1014630000;
constexpr int k1463Wired = 0;         
constexpr int k1463LowFlag = 1;       
constexpr int k1463OnceUsed = 2;      

constexpr int k1464Base = 1014640000;
constexpr int k1464Wired = 0;         
constexpr int k1464HitFlag = 1;       
constexpr int k1464DrainUntil = 2;    
constexpr int k1464SealUntil = 3;     

constexpr int k1464SealHandle = 146401;   

 
constexpr int k1463Chances = 1;       
constexpr int k1463AttachPct = 50;    

 

struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
const std::vector<int>* live_row_db(BattleContext* ctx, int owner, int mark_id) {
    if (!ctx || owner < 0 || owner > 1 || ctx->on_stage[owner] < 0
        || ctx->on_stage[owner] > 5) {
        return nullptr;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    if (host.soulMark.id != mark_id) {
        return nullptr;
    }
    return &host.soulMark.args.owned_int_args;
}

int live_db_at(const std::vector<int>* db, int idx, int fallback) {
    if (db && idx >= 0 && idx < static_cast<int>(db->size())) {
        return (*db)[static_cast<std::size_t>(idx)];
    }
    return fallback;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

void erase_int(BattleContext* ctx, int key) {
    ctx->plugin_storage.erase(key);
}

 
int positive_level_count(const BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < kBattleStatSlots; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

 

 
EffectResult k406_1460_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int wired_key = k1460Base + owner * kOwnerStride + k1460Wired;
    if (read_int(ctx, wired_key) == 1) {
        return EffectResult::kOk;    
    }
    write_int(ctx, wired_key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage
                || !g_core->apply_anomaly_checked) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1460) || c->is_boss_challenge) {
                return;    
            }
            const std::vector<int>* db = live_row_db(c, owner, kMark1460);
            const int per = live_db_at(db, 2, 80);       
            const int petrify_pct = live_db_at(db, 3, 50);   
            const int comp_pct = live_db_at(db, 4, 50);      
            const int opp = 1 - owner;
            const int boosts = positive_level_count(c, opp);
            if (boosts > 0) {
                 
                const int attach = boosts * per;
                if (attach > 0) {
                    (void)g_core->deal_pink_damage(c, opp, attach, DamageKind::FIXED,
                                                   owner);
                }
                return;    
            }
             
            write_int(c, k1460Base + owner * kOwnerStride + k1460PetrifyAudit,
                      petrify_pct);    
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, static_cast<int>(AbnormalStatusId::Petrify),
                random_anomaly_duration(), owner, petrify_pct, ChanceSource::SoulMark);
            if (anomaly_triggered(r)) {
                write_int(c, k1460Base + owner * kOwnerStride + k1460PetrifyLand,
                          read_int(c, k1460Base + owner * kOwnerStride
                                       + k1460PetrifyLand)
                              + 1);    
                return;
            }
            if (!anomaly_triggered(r) && comp_pct > 0) {
                write_int(c, k1460Base + owner * kOwnerStride + k1460CompStamp,
                          c->roundCount + 1);
            }
        });
    return EffectResult::kOk;
}

 
 
EffectResult k406_1460_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1460)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1460);
    const int cleared = g_core->clear_stat_drops(ctx, owner);
    if (cleared > 0) {    
        const int pl = db_at(row, 0, 1);       
        const int amp = db_at(row, 1, 50);     
        if (pl > 0) {
             
             
            write_int(ctx, k1460Base + owner * kOwnerStride + k1460ClearStamp,
                      ctx->roundCount + 1);
        }
        if (amp > 0) {
            ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);    
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k406_1460_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner,
                                                                     kMark1460)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1460Base + owner * kOwnerStride;
    const HostRow row = host_row(ctx, a, kMark1460);
    const int clear_stamp = read_int(ctx, base + k1460ClearStamp);
    if (clear_stamp > 0 && clear_stamp == ctx->roundCount + 1) {
        erase_int(ctx, base + k1460ClearStamp);
        const int pl = db_at(row, 0, 1);
        if (pl > 0) {
            ctx->ws.preemptive_level[owner] += pl;    
        }
    }
    const int comp_stamp = read_int(ctx, base + k1460CompStamp);
    if (comp_stamp > 0 && comp_stamp == ctx->roundCount) {
        erase_int(ctx, base + k1460CompStamp);
        const int comp = db_at(row, 4, 50);
        if (comp > 0) {
            ctx->ws.damage_add_pct[owner] += static_cast<float>(comp);    
        }
    }
    return EffectResult::kOk;
}

 

 
EffectResult k406_1463_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int wired_key = k1463Base + owner * kOwnerStride + k1463Wired;
    if (read_int(ctx, wired_key) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, wired_key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->heal_amount) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1463) || c->is_boss_challenge) {
                return;
            }
            const int pct = live_db_at(live_row_db(c, owner, kMark1463), 0, 50);
            if (pct <= 0) {
                return;
            }
            (void)g_core->heal_amount(c, owner, d.final * pct / 100);    
        });
    return EffectResult::kOk;
}

 
EffectResult k406_1463_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1463)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1463);
    const int denom = db_at(row, 1, 2);    
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    const bool low = self.hp > 0 && max_hp > 0 && denom > 0
                  && self.hp * denom < max_hp;    
    write_int(ctx, k1463Base + owner * kOwnerStride + k1463LowFlag, low ? 1 : 0);
    return EffectResult::kOk;
}

 
EffectResult k406_1463_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1463)) {
        return EffectResult::kOk;
    }
    const int base = k1463Base + owner * kOwnerStride;
    const int low = read_int(ctx, base + k1463LowFlag);
    erase_int(ctx, base + k1463LowFlag);    
    if (low != 1) {
        return EffectResult::kOk;
    }
    if (read_int(ctx, base + k1463OnceUsed) >= k1463Chances) {
        return EffectResult::kOk;    
    }
     
    const int raw = ctx->ws.raw_attack_damage[owner];
    const int amount = raw * k1463AttachPct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    write_int(ctx, base + k1463OnceUsed, read_int(ctx, base + k1463OnceUsed) + 1);
    (void)g_core->deal_pink_damage(ctx, 1 - owner, amount, DamageKind::PERCENT_VALUE,
                                   owner);
    return EffectResult::kOk;
}

 

 
EffectResult k406_1464_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int wired_key = k1464Base + owner * kOwnerStride + k1464Wired;
    if (read_int(ctx, wired_key) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, wired_key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || c->is_boss_challenge) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1464)) {
                return;
            }
            write_int(c, k1464Base + owner * kOwnerStride + k1464HitFlag, 1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult k406_1464_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1464)) {
        return EffectResult::kOk;
    }
    const int seal_until = read_int(ctx, k1464Base + owner * kOwnerStride
                                            + k1464SealUntil);
    if (seal_until > 0 && seal_until <= ctx->roundCount) {
        if (seal_until == ctx->roundCount) {
            (void)g_core->seal_skill(ctx,  owner,  1 - owner,
                                      k1464SealHandle,
                                      true,  false,
                                      0,  1,
                                      true,  -1,
                                     EffectScope::ON_STAGE,  false,
                                      100,
                                      false);
        }
        erase_int(ctx, k1464Base + owner * kOwnerStride + k1464SealUntil);
    }
    return EffectResult::kOk;
}

 
EffectResult k406_1464_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1464) || ctx->is_boss_challenge) {
        return EffectResult::kOk;
    }
    const int base = k1464Base + owner * kOwnerStride;
    const HostRow row = host_row(ctx, a, kMark1464);
    const std::vector<int>* db = row.db;
    const int attach_denom = db_at(row, 0, 3);    
    const int low_gate = db_at(row, 1, 300);      
    const int drain_denom = db_at(row, 2, 3);     
    const int high_gate = db_at(row, 3, 300);     
    const int opp = 1 - owner;
     
    const int hit = read_int(ctx, base + k1464HitFlag);
    erase_int(ctx, base + k1464HitFlag);    
    if (hit == 1) {
        const int drain_until = read_int(ctx, base + k1464DrainUntil);
        erase_int(ctx, base + k1464DrainUntil);    
         
         
        if (drain_until > 0 && drain_until == ctx->roundCount) {
             
            if (drain_denom > 0 && g_core->drain_hp) {
                (void)g_core->drain_hp(ctx, owner, opp, drain_denom);
            }
        } else if (attach_denom > 0 && g_core->deal_pink_damage) {
             
            const int foe_max = resolve_pet_max_hp(ctx->getPet(opp));
            const int amount = foe_max / attach_denom;
            if (amount > 0) {
                (void)g_core->deal_pink_damage(ctx, opp, amount,
                                               DamageKind::PERCENT_VALUE, owner);
            }
        }
    } else {
        erase_int(ctx, base + k1464DrainUntil);    
    }
     
    const int raw = ctx->ws.raw_attack_damage[owner];    
    if (raw < low_gate && drain_denom > 0) {
        write_int(ctx, base + k1464DrainUntil, ctx->roundCount + 1);    
    } else {
        erase_int(ctx, base + k1464DrainUntil);    
    }
    if (raw > high_gate) {
        write_int(ctx, base + k1464SealUntil, ctx->roundCount + 1);    
    } else {
        erase_int(ctx, base + k1464SealUntil);
    }
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMark1460, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k406_1460_arm,
                                   false,  true, SoulScope::STAGE,
                                   true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k406_1460_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k406_1460_fmr,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark1463, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k406_1463_arm,
                                   false,  true, SoulScope::STAGE,
                                   true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k406_1463_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k406_1463_round_end,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark1464, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k406_1464_arm,
                                   false,  true, SoulScope::STAGE,
                                   true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k406_1464_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k406_1464_round_end,
                                    false,  false, SoulScope::STAGE,
                                    true)});
