 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark1475 = 1475;
constexpr int kMark1561 = 1561;
constexpr int kMark1630 = 1630;

constexpr int kSleep = static_cast<int>(AbnormalStatusId::Sleep);   
constexpr int kCombatStatCount = 6;   
constexpr int kOwnerStride = 16;      

 
constexpr int k1475Base = 1004750000;
constexpr int k1475RoundAStamp = 0;    
constexpr int k1475DrainDenom = 1;     
constexpr int k1475SleepPct = 2;       
constexpr int k1475DrainWatchArmed = 3;    
constexpr int k1475DrainWatchId = 4;       
constexpr int k1475BeqShield = 5;      
constexpr int k1475BeqCover = 6;       
constexpr int k1475BeqWatchArmed = 7;      
constexpr int k1475BeqWatchId = 8;         
constexpr int k1475SleepAudit = 9;     
constexpr int k1475DeathEpoch = 10;    
constexpr int k1475SleepLand = 11;     

constexpr int k1561Base = 1005610000;
constexpr int k1561PlLedger = 0;       
constexpr int k1561AmpLedger = 1;      
constexpr int k1561Wired = 2;          
constexpr int k1561HealTicketSid = 3;  

constexpr int k1630Base = 1006300000;
constexpr int k1630PlLedger = 0;       
constexpr int k1630TriggerRound = 1;   
constexpr int k1630WindPct = 2;        
constexpr int k1630DblFlag = 3;        
constexpr int k1630Wired = 4;          
constexpr int k1630WindAudit = 5;      
constexpr int k1630WindLand = 6;       

 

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
    if (!c || owner < 0 || owner > 1 || c->on_stage[owner] < 0 || c->on_stage[owner] > 5) {
        return false;
    }
    return c->seerRobot[owner].elfPets[c->on_stage[owner]].soulMark.id == mark_id;
}

 
bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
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

 
 
 
 
template <typename Fn>
void arm_enter_watcher(BattleContext* ctx, int armed_flag, int watch_id_key, Fn&& on_enter) {
    if (read_int(ctx, armed_flag) == 1) {
        return;    
    }
    const int wid = ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE,  0, ctx->roundCount,
         0,  false,
        [armed_flag, watch_id_key,
         fn = std::forward<Fn>(on_enter)](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor < 0 || ev.actor > 1) {
                return;
            }
            if (!fn(c, ev.actor)) {
                return;    
            }
             
            c->event_center_.remove_watcher(read_int(c, watch_id_key));
            erase_int(c, armed_flag);
            erase_int(c, watch_id_key);
        },
        WatcherScope::TEAM);
    write_int(ctx, armed_flag, 1);
    write_int(ctx, watch_id_key, wid);
}

 
 
 
 

 
 
EffectResult k402_1475_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    erase_int(ctx, k1475Base + a.owner * kOwnerStride + k1475RoundAStamp);
    return EffectResult::kOk;
}

 
EffectResult k402_1475_defeat_status(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1475)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int foe = 1 - owner;
    const int foe_slot = ctx->on_stage[foe];
    if (foe_slot < 0 || foe_slot > 5) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMark1475);
    if (find_defeated_foe_slot(ctx, owner) >= 0) {
         
        const int denom = db_at(row, 2, 3);       
        const int sleep_pct = db_at(row, 3, 50);  
        const int base = k1475Base + owner * kOwnerStride;
        write_int(ctx, base + k1475DrainDenom, denom);
        write_int(ctx, base + k1475SleepPct, sleep_pct);
        arm_enter_watcher(ctx, base + k1475DrainWatchArmed, base + k1475DrainWatchId,
                           [base, owner, foe](BattleContext* c,
                                                          int entering_side) -> bool {
                              if (entering_side != foe) {
                                  return false;    
                              }
                              const int denom2 = read_int(c, base + k1475DrainDenom);
                              const int sleep_pct2 = read_int(c, base + k1475SleepPct);
                              if (denom2 <= 0 && sleep_pct2 <= 0) {
                                  return false;
                              }
                               
                              erase_int(c, base + k1475DrainDenom);
                              erase_int(c, base + k1475SleepPct);
                               
                               
                              if (denom2 > 0 && g_core && g_core->drain_hp) {
                                  (void)g_core->drain_hp(c, owner, foe, denom2);
                              }
                               
                              if (sleep_pct2 > 0 && g_core && g_core->apply_anomaly_checked) {
                                  write_int(c, base + k1475SleepAudit, sleep_pct2);
                                  const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                                      c, foe, kSleep, random_anomaly_duration(), owner,
                                      sleep_pct2, ChanceSource::SoulMark);
                                  if (anomaly_landed(r)) {
                                      write_int(c, base + k1475SleepLand,
                                                read_int(c, base + k1475SleepLand)
                                                    + 1);    
                                  }
                              }
                              return true;
                          });
        return EffectResult::kOk;
    }
     
    if (ctx->seerRobot[foe].elfPets[foe_slot].hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int pl = db_at(row, 0, 1);          
    const int amp = db_at(row, 1, 50);        
    if (pl <= 0 && amp <= 0) {
        return EffectResult::kOk;
    }
    write_int(ctx, k1475Base + owner * kOwnerStride + k1475RoundAStamp,
              ctx->roundCount + 1);
    return EffectResult::kOk;
}

 
 
EffectResult k402_1475_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1475)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int key = k1475Base + owner * kOwnerStride + k1475RoundAStamp;
     
     
    const int stamp = read_int(ctx, key);
    if (stamp <= 0 || stamp != ctx->roundCount) {
        return EffectResult::kOk;
    }
    erase_int(ctx, key);
    const HostRow row = host_row(ctx, a, kMark1475);
    const int pl = db_at(row, 0, 1);      
    const int amp = db_at(row, 1, 50);    
    if (pl > 0) {
        ctx->ws.preemptive_level[owner] += pl;    
    }
    if (amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);    
    }
    return EffectResult::kOk;
}

 
EffectResult k402_1475_death(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1475)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int slot = ctx->on_stage[owner];
    if (slot < 0 || slot > 5 || ctx->seerRobot[owner].elfPets[slot].hp > 0) {
        return EffectResult::kOk;    
    }
     
    const int epoch = ctx->pipeline_valid_id[owner];
    const int epoch_key = k1475Base + owner * kOwnerStride + k1475DeathEpoch;
    if (read_int(ctx, epoch_key) == epoch) {
        return EffectResult::kOk;
    }
    write_int(ctx, epoch_key, epoch);

    const HostRow row = host_row(ctx, a, kMark1475);
     
     
    const int heal_denom = db_at(row, 4, 3);    
    if (heal_denom > 0) {
        for (int i = 0; i < 6; ++i) {
            if (i == ctx->on_stage[owner]) {
                continue;
            }
            ElfPet& mate = ctx->seerRobot[owner].elfPets[i];
            if (mate.hp <= 0 || ctx->is_vanished(owner, i)) {
                continue;
            }
            const int cap = resolve_pet_max_hp(mate);
            const int amount = cap / heal_denom;
            if (amount > 0) {
                mate.hp = std::min(cap, mate.hp + amount);
            }
        }
    }
     
     
    const int shield = db_at(row, 5, 400);    
    const int cover = db_at(row, 6, 400);     
    if (shield > 0 || cover > 0) {
        const int base = k1475Base + owner * kOwnerStride;
        write_int(ctx, base + k1475BeqShield, shield);
        write_int(ctx, base + k1475BeqCover, cover);
        arm_enter_watcher(ctx, base + k1475BeqWatchArmed, base + k1475BeqWatchId,
                           [base](BattleContext* c, int entering_side) -> bool {
                              const int sh = read_int(c, base + k1475BeqShield);
                              const int cv = read_int(c, base + k1475BeqCover);
                              if (sh <= 0 && cv <= 0) {
                                  return false;
                              }
                              erase_int(c, base + k1475BeqShield);
                              erase_int(c, base + k1475BeqCover);
                               
                               
                              ElfPet& pet = c->seerRobot[entering_side].elfPets[
                                  c->on_stage[entering_side]];
                              if (sh > 0) {
                                  pet.shield_bank_.add(ShieldBank::kSoulShieldPriority, sh,
                                                        kMark1475,
                                                        0);
                              }
                              if (cv > 0) {
                                  pet.cover += cv;
                              }
                              return true;
                          });
    }
    return EffectResult::kOk;
}

 
 
 
 

 
 
EffectResult k402_1561_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1561Base + owner * kOwnerStride;
    erase_int(ctx, base + k1561AmpLedger);    
    const int sid_key = base + k1561HealTicketSid;
    const int sid = read_int(ctx, sid_key);
     
     
    const int new_sid = ctx->rule_center_.grant_immune(
         1 - owner, static_cast<int>(ImmunityType::HEAL_BLOCK), coverage_all(),
         0,  0, ctx->roundCount, sid,
         false, EffectScope::TEAM,  -1,  0,
         kMark1561, static_cast<int>(ImmunityTier::Modern),
        [owner](const BattleContext* c, int) {
            if (!c || !host_onstage_const(c, owner, kMark1561)) {
                return false;
            }
            return !c->is_second_mover(owner);    
        });
    write_int(ctx, sid_key, new_sid);
     
    if (read_int(ctx, base + k1561Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1561Wired, 1);
    const HostRow row = host_row(ctx, a, kMark1561);
    const int hi = db_at(row, 0, 300);        
    const int pl = db_at(row, 1, 1);          
    const int pl_cap = db_at(row, 2, 3);      
    const int lo = db_at(row, 3, 300);        
    const int step = db_at(row, 4, 30);       
    const int amp_cap = db_at(row, 5, 90);    
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, base, hi, pl, pl_cap, lo, step, amp_cap](BattleContext* c,
                                                         const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.actor == owner || ev.amount <= 0
                || !attack_damage_event(ev)) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1561)) {
                return;
            }
            if (ev.amount > hi && pl > 0) {
                 
                const int cur = read_int(c, base + k1561PlLedger);
                write_int(c, base + k1561PlLedger,
                          pl_cap > 0 ? std::min(cur + pl, pl_cap) : cur);
            } else if (ev.amount < lo && step > 0) {
                 
                const int cur = read_int(c, base + k1561AmpLedger);
                write_int(c, base + k1561AmpLedger,
                          amp_cap > 0 ? std::min(cur + step, amp_cap) : cur);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k402_1561_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1561)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1561Base + owner * kOwnerStride;
    const int pl = read_int(ctx, base + k1561PlLedger);
    if (pl > 0) {
        ctx->ws.preemptive_level[owner] += pl;    
    }
    const int amp = read_int(ctx, base + k1561AmpLedger);
    if (amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
    }
    return EffectResult::kOk;
}

 
 
 
 

 
 
EffectResult k402_1630_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1630Base + owner * kOwnerStride;
    erase_int(ctx, base + k1630PlLedger);
    erase_int(ctx, base + k1630TriggerRound);
    erase_int(ctx, base + k1630DblFlag);
    if (read_int(ctx, base + k1630Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k1630Wired, 1);
    const HostRow row = host_row(ctx, a, kMark1630);
    const int base_pct = db_at(row, 3, 40);    
    const int step = db_at(row, 4, 10);        
    const int cap = db_at(row, 5, 100);        
    if (base_pct <= 0) {
        return EffectResult::kOk;
    }
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base, base_pct, step, cap](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark1630) || c->is_boss_challenge) {
                return;
            }
            if (c->is_second_mover(owner)) {
                return;    
            }
            erase_int(c, base + k1630DblFlag);    
            int pct = read_int(c, base + k1630WindPct);
            if (pct <= 0) {
                pct = base_pct;    
            }
            write_int(c, base + k1630WindAudit, pct);    
            if (!roll_soul_percent(*c, kMark1630, 0, owner, 1 - owner, pct)) {
                return;    
            }
            write_int(c, base + k1630DblFlag, 200);      
            write_int(c, base + k1630WindPct,
                      step > 0 ? std::min(pct + step, cap) : pct);    
            write_int(c, base + k1630WindLand, read_int(c, base + k1630WindLand) + 1);
        },
        WatcherScope::TEAM);
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, base](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark1630) || c->is_boss_challenge) {
                return;
            }
            const int flag = read_int(c, base + k1630DblFlag);
            if (flag <= 0) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != 1 - owner || !d.isRed
                || d.final <= 0) {
                return;    
            }
            d.final = d.final * flag / 100;
            erase_int(c, base + k1630DblFlag);    
        });
    return EffectResult::kOk;
}

 
 
EffectResult k402_1630_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1630Base + owner * kOwnerStride;
    erase_int(ctx, base + k1630TriggerRound);    
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(1 - owner);
    if (!(self.hp > 0 && foe.hp > 0 && self.hp > foe.hp)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMark1630);
    const int up = db_at(row, 0, 1);           
    const int pl = db_at(row, 1, 1);           
    const int pl_cap = db_at(row, 2, 3);       
    if (up > 0) {
        for (int i = 0; i < kCombatStatCount; ++i) {
            (void)g_core->stat_change(ctx, owner, i, up);    
        }
    }
    if (pl > 0) {
        const int cur = read_int(ctx, base + k1630PlLedger);
        write_int(ctx, base + k1630PlLedger,
                  pl_cap > 0 ? std::min(cur + pl, pl_cap) : cur);
        write_int(ctx, base + k1630TriggerRound, ctx->roundCount + 1);
    }
    return EffectResult::kOk;
}

 
EffectResult k402_1630_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, kMark1630)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k1630Base + owner * kOwnerStride;
    if (read_int(ctx, base + k1630TriggerRound) != ctx->roundCount + 1) {
        return EffectResult::kOk;
    }
    erase_int(ctx, base + k1630TriggerRound);
    const int pl = read_int(ctx, base + k1630PlLedger);
    if (pl > 0) {
        ctx->ws.preemptive_level[owner] += pl;
    }
    return EffectResult::kOk;
}

 
EffectResult k402_1630_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    erase_int(ctx, k1630Base + a.owner * kOwnerStride + k1630DblFlag);
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMark1475, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k402_1475_enter,
                                false,  true, SoulScope::STAGE,
                                true),
                         SOUL_NODE(State::BATTLE_OPPONENT_DEFEAT_STATUS,
                                   &k402_1475_defeat_status,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k402_1475_fmr,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVER_DEATH, &k402_1475_death,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_SECOND_MOVER_DEATH, &k402_1475_death,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark1561, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k402_1561_enter,
                                    false,  true, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k402_1561_fmr,
                                    false,  false, SoulScope::STAGE,
                                    true)});

SOUL_PROGRAM(kMark1630, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k402_1630_enter,
                                    false,  true, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k402_1630_round_start,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k402_1630_fmr,
                                    false,  false, SoulScope::STAGE,
                                    true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k402_1630_round_end,
                                    false,  false, SoulScope::STAGE,
                                    true)});
