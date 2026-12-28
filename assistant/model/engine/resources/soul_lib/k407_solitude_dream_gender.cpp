 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/elf-pet.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1646 = 1646;
constexpr int kMark1565 = 1565;

 
constexpr int kDeathChanceSite = 0;
constexpr int kMitigateChanceSite = 1;
constexpr int kDoubleChanceSite = 2;

constexpr int kSleep = static_cast<int>(AbnormalStatusId::Sleep);     
constexpr int kFear = static_cast<int>(AbnormalStatusId::Fear);       
constexpr int kCombatStatCount = 6;    
constexpr int kOwnerStride = 16;       

 
constexpr int k1646Base = 1016460000;
constexpr int k1646AStamp = 0;         
constexpr int k1646BFail = 1;          
constexpr int k1646CFail = 2;          
constexpr int k1646BPendAmt = 3;       
constexpr int k1646BPendStamp = 4;     
constexpr int k1646CPendAmt = 5;       
constexpr int k1646CPendStamp = 6;     
constexpr int k1646BLedger = 7;        
constexpr int k1646CLedger = 8;        
constexpr int k1646DeathAudit = 9;     
constexpr int k1646DeathLand = 10;     
constexpr int k1646HealLand = 11;      
constexpr int k1646CutLand = 12;       
constexpr int k1646Wired = 13;         
constexpr int k1646BAudit = 14;        
constexpr int k1646CAudit = 15;        

constexpr int k1565Base = 1015650000;
constexpr int k1565FirstDone = 0;      
constexpr int k1565Wired = 1;          
constexpr int k1565BreakAudit = 2;     
constexpr int k1565BreakLand = 3;      
constexpr int k1565FearAudit = 4;      
constexpr int k1565FearLand = 5;       

 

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

 
bool host_onstage_const(const BattleContext* c, int owner, int mark_id) {
    if (!c || owner < 0 || owner > 1 || c->on_stage[owner] < 0
        || c->on_stage[owner] > 5) {
        return false;
    }
    return c->seerRobot[owner].elfPets[c->on_stage[owner]].soulMark.id == mark_id;
}

 
bool foe_is_male(const BattleContext* c, int owner) {
    if (!c || owner < 0 || owner > 1) {
        return false;
    }
    const int foe = 1 - owner;
    if (c->on_stage[foe] < 0 || c->on_stage[foe] > 5) {
        return false;
    }
    const ElfPet& foe_pet = c->seerRobot[foe].elfPets[c->on_stage[foe]];
    return foe_pet.hp > 0 && foe_pet.gender == Gender::MALE;
}

 
bool executed_skill_this_round(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->skill_use_seq[owner] > ctx->ws.skill_use_seq_round_start[owner];
}

bool executed_skill_is_attack(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute);
}

 
bool attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 
 
 
 
 
 
 

 
 
EffectResult k407_1646_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1646Base + owner * kOwnerStride;
    erase_int(ctx, base + k1646AStamp);
    erase_int(ctx, base + k1646BFail);
    erase_int(ctx, base + k1646CFail);
    if (read_int(ctx, base + k1646Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1646Wired, 1);
    const HostRow row = host_row(ctx, a, kMark1646);
    const int b_base_pct = db_at(row, 2, 50);    
    const int b_step = db_at(row, 4, 20);        
    const int b_pl = db_at(row, 3, 1);           
    const int c_base_pct = db_at(row, 5, 50);    
    const int c_step = db_at(row, 7, 20);        
    const int c_pl = db_at(row, 6, 1);           

     
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, base, b_base_pct, b_step, b_pl](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!host_onstage_const(c, owner, kMark1646) || c->is_boss_challenge) {
                return;    
            }
            const int pct = read_int(c, base + k1646BLedger) > 0
                                ? read_int(c, base + k1646BLedger)
                                : b_base_pct;    
            write_int(c, base + k1646BAudit, pct);    
            if (!roll_soul_percent(*c, kMark1646, kMitigateChanceSite, owner, d.attackerId, pct)) {
                 
                write_int(c, base + k1646BFail, 1);
                write_int(c, base + k1646BLedger, pct + b_step);    
                return;
            }
             
            d.reduce_extra(50);
            write_int(c, base + k1646BPendAmt, read_int(c, base + k1646BPendAmt) + b_pl);
            write_int(c, base + k1646BPendStamp, c->roundCount + 1);
        });

     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, base, c_base_pct, c_step, c_pl](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != 1 - owner || !d.isRed
                || d.final <= 0) {
                return;    
            }
            if (!host_onstage_const(c, owner, kMark1646) || c->is_boss_challenge) {
                return;
            }
            const int pct = read_int(c, base + k1646CLedger) > 0
                                ? read_int(c, base + k1646CLedger)
                                : c_base_pct;
            write_int(c, base + k1646CAudit, pct);    
            if (!roll_soul_percent(*c, kMark1646, kDoubleChanceSite, owner, d.defenderId, pct)) {
                write_int(c, base + k1646CFail, 1);
                write_int(c, base + k1646CLedger, pct + c_step);    
                return;
            }
             
            d.final = d.final * 2;
            write_int(c, base + k1646CPendAmt, read_int(c, base + k1646CPendAmt) + c_pl);
            write_int(c, base + k1646CPendStamp, c->roundCount + 1);
        });
    return EffectResult::kOk;
}

 
EffectResult k407_1646_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1646Base + owner * kOwnerStride;
    if (!onstage_has_soul_mark(ctx, owner, kMark1646)) {
        return EffectResult::kOk;
    }
    if (ctx->has_any_active_abnormal_status(owner)) {
        write_int(ctx, base + k1646AStamp, ctx->roundCount + 1);
    }
    return EffectResult::kOk;
}

 
EffectResult k407_1646_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1646Base + owner * kOwnerStride;
    if (!onstage_has_soul_mark(ctx, owner, kMark1646)) {
        return EffectResult::kOk;    
    }
    const int b_stamp = read_int(ctx, base + k1646BPendStamp);
    if (b_stamp > 0 && b_stamp == ctx->roundCount) {
        const int amt = read_int(ctx, base + k1646BPendAmt);
        if (amt > 0) {
            ctx->ws.preemptive_level[1 - owner] -= amt;    
        }
        erase_int(ctx, base + k1646BPendAmt);
        erase_int(ctx, base + k1646BPendStamp);
    }
    const int c_stamp = read_int(ctx, base + k1646CPendStamp);
    if (c_stamp > 0 && c_stamp == ctx->roundCount) {
        const int amt = read_int(ctx, base + k1646CPendAmt);
        if (amt > 0) {
            ctx->ws.preemptive_level[owner] += amt;    
        }
        erase_int(ctx, base + k1646CPendAmt);
        erase_int(ctx, base + k1646CPendStamp);
    }
    return EffectResult::kOk;
}

 
EffectResult k407_1646_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->force_hp_to_zero || !g_core->stat_change
        || !g_core->heal_amount || !g_core->reduce_max_hp_pct) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark1646)) {
        return EffectResult::kOk;
    }
    const int base = k1646Base + owner * kOwnerStride;
    const int foe = 1 - owner;
    const HostRow row = host_row(ctx, a, kMark1646);

     
    const int a_stamp = read_int(ctx, base + k1646AStamp);
    erase_int(ctx, base + k1646AStamp);    
    if (a_stamp > 0 && a_stamp == ctx->roundCount + 1) {
        const int foe_slot = ctx->on_stage[foe];
        if (foe_slot >= 0 && foe_slot <= 5 && ctx->seerRobot[foe].elfPets[foe_slot].hp > 0
            && executed_skill_this_round(ctx, foe) && executed_skill_is_attack(ctx, foe)) {
            const int death_base = db_at(row, 0, 10);    
            int pct = death_base;
             
             
             
            if (g_core->has_active_anomaly && g_core->has_active_anomaly(ctx, foe, kSleep)) {
                pct = death_base * 2;
            }
            write_int(ctx, base + k1646DeathAudit, pct);    
            if (roll_soul_percent(*ctx, kMark1646, kDeathChanceSite, owner, foe, pct)) {
                (void)g_core->force_hp_to_zero(ctx, foe, owner);    
                write_int(ctx, base + k1646DeathLand,
                          read_int(ctx, base + k1646DeathLand) + 1);
            } else {
                 
                const int down = db_at(row, 1, 1);
                if (down > 0) {
                    for (int i = 0; i < kCombatStatCount; ++i) {
                        (void)g_core->stat_change(ctx, foe, i, -down);
                    }
                }
            }
        }
    }

     
    if (read_int(ctx, base + k1646BFail) == 1) {
        erase_int(ctx, base + k1646BFail);
        const ElfPet& self = ctx->getPet(owner);
        if (self.hp > 0) {
            const int max_hp = resolve_pet_max_hp(self);
            if (max_hp / 3 > 0) {
                (void)g_core->heal_amount(ctx, owner, max_hp / 3);
                write_int(ctx, base + k1646HealLand,
                          read_int(ctx, base + k1646HealLand) + 1);
            }
        }
    }
     
    if (read_int(ctx, base + k1646CFail) == 1) {
        erase_int(ctx, base + k1646CFail);
        const int foe_slot2 = ctx->on_stage[foe];
        if (foe_slot2 >= 0 && foe_slot2 <= 5
            && ctx->seerRobot[foe].elfPets[foe_slot2].hp > 0) {
            (void)g_core->reduce_max_hp_pct(ctx, foe, foe_slot2, 100 / 3, 0);
            write_int(ctx, base + k1646CutLand, read_int(ctx, base + k1646CutLand) + 1);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k407_1565_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->break_round_effects || !g_core->clear_stat_boosts
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int base = k1565Base + owner * kOwnerStride;
     
    if (read_int(ctx, base + k1565FirstDone) != 1) {
        write_int(ctx, base + k1565FirstDone, 1);
        const HostRow row = host_row(ctx, a, kMark1565);
        const int declare = db_at(row, 0, 100);    
        if (!ctx->is_boss_challenge && foe_is_male(ctx, owner) && declare > 0) {
            write_int(ctx, base + k1565BreakAudit, declare);    
            (void)g_core->break_round_effects(ctx, 1 - owner);
            (void)g_core->clear_stat_boosts(ctx, 1 - owner);
            write_int(ctx, base + k1565BreakLand,
                      read_int(ctx, base + k1565BreakLand) + 1);
        }
    }
     
    if (read_int(ctx, base + k1565Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1565Wired, 1);
    const HostRow row = host_row(ctx, a, kMark1565);
    const int low_gate = db_at(row, 2, 300);     
    const int attach_pct = db_at(row, 3, 100);   
    const int mitigate_pct = db_at(row, 4, 50);  
    const int high_gate = db_at(row, 5, 400);    
    const int fear_pct = db_at(row, 6, 100);     

     
    ctx->register_default_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, mitigate_pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || mitigate_pct <= 0) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!host_onstage_const(c, owner, kMark1565) || c->is_boss_challenge) {
                return;
            }
             
            if (d.attackerId < 0 || d.attackerId > 1) {
                return;
            }
            const ElfPet& attacker =
                c->seerRobot[d.attackerId].elfPets[c->on_stage[d.attackerId]];
            if (attacker.gender != Gender::MALE) {
                return;
            }
            d.reduce_general(mitigate_pct);
        });

     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, low_gate, attach_pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != 1 - owner || !d.isRed
                || d.final <= 0) {
                return;    
            }
            if (!host_onstage_const(c, owner, kMark1565) || c->is_boss_challenge) {
                return;
            }
            if (d.final >= low_gate) {
                return;    
            }
            if (!foe_is_male(c, owner)) {
                return;    
            }
            const int attach = d.final * attach_pct / 100;
            if (attach > 0) {
                (void)g_core->deal_pink_damage(c, 1 - owner, attach, DamageKind::FIXED,
                                               owner);
            }
        });

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, high_gate, fear_pct](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.target != owner || ev.actor == owner || ev.amount <= 0
                || !attack_damage_event(ev)) {
                return;    
            }
            if (!host_onstage_const(c, owner, kMark1565) || c->is_boss_challenge) {
                return;
            }
            if (ev.amount <= high_gate) {
                return;    
            }
            if (ev.actor < 0 || ev.actor > 1) {
                return;
            }
            const ElfPet& attacker = c->seerRobot[ev.actor].elfPets[c->on_stage[ev.actor]];
            if (attacker.gender != Gender::MALE) {
                return;    
            }
            write_int(c, k1565Base + owner * kOwnerStride + k1565FearAudit,
                      fear_pct);    
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, ev.actor, kFear, random_anomaly_duration(), owner, fear_pct,
                ChanceSource::SoulMark);
            if (r == ApplyAnomalyResult::SUCCESS
                || r == ApplyAnomalyResult::DURATION_EXTENDED
                || r == ApplyAnomalyResult::REPLACED_EXISTING
                || r == ApplyAnomalyResult::CONVERTED) {
                write_int(c, k1565Base + owner * kOwnerStride + k1565FearLand,
                          read_int(c, k1565Base + owner * kOwnerStride + k1565FearLand)
                              + 1);    
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k407_1565_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark1565)) {
        return EffectResult::kOk;
    }
    if (!foe_is_male(ctx, owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1565);
    const int amp = db_at(row, 1, 50);    
    if (amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
    }
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMark1646, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k407_1646_enter,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k407_1646_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k407_1646_fmr,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k407_1646_round_end,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark1565, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k407_1565_enter,
                                    false,  true, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k407_1565_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true)});
