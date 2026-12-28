 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kIncinerate = static_cast<int>(AbnormalStatusId::Incinerate);   
constexpr int kBurn = static_cast<int>(AbnormalStatusId::Burn);               
constexpr int kFatigue = static_cast<int>(AbnormalStatusId::Fatigue);         

 
constexpr int k1474WireSkill = 994740000;    
constexpr int k1474WireTake = 994740010;     
constexpr int k1474WireDetect = 994740020;   
constexpr int k1474Mode = 994740030;         
constexpr int k1474CritPend = 994740040;     
constexpr int k1474FixCount = 994740050;     
constexpr int k1474AuditInc = 994740060;     
constexpr int k1474AuditBurn = 994740070;    
constexpr int k1474AmpIn = 994740080;        
constexpr int k1474AmpOut = 994740090;       
constexpr int k1474IncStat = 994740100;      

constexpr int k1151Mode = 991151000;         
constexpr int k1151WireSkill = 991151010;    
constexpr int k1151WireDetect = 991151020;   
constexpr int k1151DblFlag = 991151030;      
constexpr int k1151AuditInc = 991151040;     
constexpr int k1151AuditDbl = 991151050;     
constexpr int k1151DblIn = 991151060;        
constexpr int k1151DblOut = 991151070;       
constexpr int k1151IncStat = 991151080;      
constexpr int k1151DblStat = 991151090;      

constexpr int k1237Mode = 991237000;         
constexpr int k1237WireSkill = 991237010;    
constexpr int k1237Ramp = 991237020;         
constexpr int k1237Audit = 991237030;        
constexpr int k1237Land = 991237040;         

 
constexpr int k1151SealHandle = 115101;

 

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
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
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

void write_int(BattleContext* ctx, int key, int v) {
    ctx->plugin_storage[key] = v;
}

int read_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
}

 
bool has_any_anomaly(BattleContext* ctx, int side) {
    if (!g_core || !g_core->has_active_anomaly) {
        return false;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 
bool has_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 
bool attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 
 
 
 

 
bool row1474_is_partner(BattleContext* ctx, int owner) {
    const int slot = ctx->find_pet_with_soulmark(owner, 1474);
    if (slot < 0 || slot > 5) {
        return false;
    }
    const std::vector<int>& tags = ctx->seerRobot[owner].elfPets[slot].soulMark.kind_tags;
    for (int tag : tags) {
        if (tag == 12) {
            return true;
        }
    }
    return false;
}

 
EffectResult k400_1474_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(k1474Mode + owner);      
    ctx->plugin_storage.erase(k1474CritPend + owner);
    ctx->plugin_storage.erase(k1474FixCount + owner);
     
    if (!ctx->plugin_storage.count(k1474WireSkill + owner)) {
        ctx->plugin_storage.emplace(k1474WireSkill + owner, 1);
        const HostRow row = host_row(ctx, a, 1474);
        const int inc_pct = db_at(row, 1, 50);         
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner, inc_pct](BattleContext* c, const BattleEvent& ev) {
                if (!c || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.actor != owner || ev.used_attribute) {
                    return;                             
                }
                if (!onstage_has_soul_mark(c, owner, 1474)) {
                    return;
                }
                write_int(c, k1474AuditInc + owner, inc_pct);    
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    c, 1 - owner, kIncinerate, random_anomaly_duration(), owner,
                    inc_pct, ChanceSource::SoulMark);
                if (anomaly_triggered(r)) {
                    write_int(c, k1474IncStat + owner,
                              read_int(c, k1474IncStat + owner) + 1);    
                }
                if (!anomaly_triggered(r)) {
                     
                    write_int(c, k1474CritPend + owner, c->roundCount + 1);
                }
            },
            WatcherScope::TEAM);
    }
     
    if (!ctx->plugin_storage.count(k1474WireTake + owner)) {
        ctx->plugin_storage.emplace(k1474WireTake + owner, 1);
        const HostRow row = host_row(ctx, a, 1474);
        const int burn_pct = db_at(row, 2, 100);       
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner, burn_pct](BattleContext* c, const BattleEvent& ev) {
                if (!c || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.target != owner || ev.actor == owner || ev.amount <= 0
                    || !attack_damage_event(ev)) {
                    return;                             
                }
                if (!onstage_has_soul_mark(c, owner, 1474)) {
                    return;
                }
                write_int(c, k1474AuditBurn + owner, burn_pct);    
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    c, ev.actor, kBurn, random_anomaly_duration(), owner,
                    burn_pct, ChanceSource::SoulMark);
                if (!anomaly_triggered(r)) {
                     
                    write_int(c, k1474FixCount + owner, read_int(c, k1474FixCount + owner) + 1);
                }
            },
            WatcherScope::TEAM);
    }
     
    if (!ctx->plugin_storage.count(k1474WireDetect + owner)) {
        ctx->plugin_storage.emplace(k1474WireDetect + owner, 1);
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, 1474)) {
                    return;
                }
                if (row1474_is_partner(c, owner)) {
                    return;                             
                }
                if (read_int(c, k1474Mode + owner) != 1) {
                    return;                             
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != 1 - owner || !d.isRed || d.final <= 0) {
                    return;                             
                }
                const int slot = c->find_pet_with_soulmark(owner, 1474);
                const std::vector<int>* db = slot < 0 || slot > 5
                    ? nullptr
                    : &c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
                const int amp = (db && db->size() > 0) ? (*db)[0] : 50;    
                if (amp <= 0) {
                    return;
                }
                write_int(c, k1474AmpIn + owner, d.final);         
                d.final = d.final * (100 + amp) / 100;             
                write_int(c, k1474AmpOut + owner, d.final);        
            });
    }
    return EffectResult::kOk;
}

 
EffectResult k400_1474_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1474)) {
        return EffectResult::kOk;
    }
    write_int(ctx, k1474Mode + a.owner, has_any_anomaly(ctx, 1 - a.owner) ? 1 : 0);
    return EffectResult::kOk;
}

 
 
EffectResult k400_1474_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1474)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const auto pit = ctx->plugin_storage.find(k1474CritPend + owner);
    if (pit != ctx->plugin_storage.end()
        && any_int_or(pit->second, -1) == ctx->roundCount) {
        ctx->plugin_storage.erase(pit);
        ctx->ws.must_crit[owner] = true;    
    }
    if (!row1474_is_partner(ctx, owner) || read_int(ctx, k1474Mode + owner) != 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1474);
    const int amp = db_at(row, 0, 100);               
    if (amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
    }
    return EffectResult::kOk;
}

 
EffectResult k400_1474_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1474)) {
        return EffectResult::kOk;
    }
    const int count = read_int(ctx, k1474FixCount + owner);
    ctx->plugin_storage.erase(k1474FixCount + owner);    
    if (count <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;                        
    }
    const HostRow row = host_row(ctx, a, 1474);
    const int denom = db_at(row, 3, 3);                  
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    const int unit = resolve_pet_max_hp(ctx->getPet(owner)) / denom;
    if (unit <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, 1 - owner, unit * count,
                                   DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
 
 

 
int row1151_multiplier(BattleContext* ctx, int owner) {
    const int slot = ctx->find_pet_with_soulmark(owner, 1151);
    if (slot < 0 || slot > 5) {
        return 200;
    }
    const std::vector<int>& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    return db.size() >= 6 ? 250 : 200;    
}

 
EffectResult k400_1151_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->clear_stat_boosts || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1151)) {
        return EffectResult::kOk;
    }
    const int opp = a.opp;
    if (!has_boost(ctx, opp)) {
        write_int(ctx, k1151Mode + owner, 2);            
        return EffectResult::kOk;
    }
    write_int(ctx, k1151Mode + owner, 0);
    (void)g_core->clear_stat_boosts(ctx, opp);           
    const HostRow row = host_row(ctx, a, 1151);
    const int inc_pct = db_at(row, 0, 60);               
    write_int(ctx, k1151AuditInc + owner, inc_pct);      
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, kIncinerate, random_anomaly_duration(), owner, inc_pct,
        ChanceSource::SoulMark);
    if (anomaly_landed(r)) {
        write_int(ctx, k1151IncStat + owner,
                  read_int(ctx, k1151IncStat + owner) + 1);      
    }
    return EffectResult::kOk;
}

 
EffectResult k400_1151_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1151)) {
        return EffectResult::kOk;
    }
    if (read_int(ctx, k1151Mode + a.owner) != 2) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1151);
    const int preempt = db_at(row, 1, 1);                
    if (preempt > 0) {
        ctx->ws.preemptive_level[a.owner] += preempt;
    }
    return EffectResult::kOk;
}

 
EffectResult k400_1151_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(k1151Mode + owner);        
    ctx->plugin_storage.erase(k1151DblFlag + owner);
    if (ctx->plugin_storage.count(k1151WireSkill + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(k1151WireSkill + owner, 1);
    const HostRow row = host_row(ctx, a, 1151);
    const int dbl_pct = db_at(row, 2, 40);               
    const int seal_rounds = db_at(row, 3, 2);            
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, dbl_pct, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->seal_skill) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;                                   
            }
            if (!onstage_has_soul_mark(c, owner, 1151)) {
                return;
            }
             
            c->plugin_storage.erase(k1151DblFlag + owner);
            write_int(c, k1151AuditDbl + owner, dbl_pct);            
            if (roll_soul_percent(*c, 1151, 0, owner, 1 - owner, dbl_pct)) {
                 
                const int factor = row1151_multiplier(c, owner);
                if (factor == 250) c->ws.damage_add_pct[owner] += factor - 100;
                else write_int(c, k1151DblFlag + owner, factor);
                write_int(c, k1151DblStat + owner,
                          read_int(c, k1151DblStat + owner) + 1);    
            } else if (seal_rounds > 0) {
                 
                (void)g_core->seal_skill(c,  owner,  1 - owner,
                                          k1151SealHandle,
                                          true,  false,
                                          0,  seal_rounds,
                                          true,  -1,
                                         EffectScope::ON_STAGE,  false,
                                          100,  false);
            }
        },
        WatcherScope::TEAM);
     
    if (!ctx->plugin_storage.count(k1151WireDetect + owner)) {
        ctx->plugin_storage.emplace(k1151WireDetect + owner, 1);
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, 1151)) {
                    return;
                }
                const int flag = read_int(c, k1151DblFlag + owner);
                if (flag <= 0) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != owner || d.defenderId != 1 - owner || !d.isRed
                    || d.final <= 0) {
                    return;                               
                }
                write_int(c, k1151DblIn + owner, d.final);
                d.final = d.final * flag / 100;
                write_int(c, k1151DblOut + owner, d.final);
                c->plugin_storage.erase(k1151DblFlag + owner);    
            });
    }
    return EffectResult::kOk;
}

 
EffectResult k400_1151_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(k1151DblFlag + a.owner);
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k400_1237_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1237)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1237);
    const int atk_up = db_at(row, 0, 2);                 
    const int spd_up = db_at(row, 1, 2);                 
    if (atk_up != 0) {
        (void)g_core->stat_change(ctx, owner, kAbilityLevelIndexAttack, atk_up);
    }
    if (spd_up != 0) {
        (void)g_core->stat_change(ctx, owner, kAbilityLevelIndexSpeed, spd_up);
    }
     
    write_int(ctx, k1237Mode + owner, has_any_anomaly(ctx, 1 - owner) ? 2 : 1);
    return EffectResult::kOk;
}

 
EffectResult k400_1237_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1237)) {
        return EffectResult::kOk;
    }
    if (read_int(ctx, k1237Mode + a.owner) != 2) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1237);
    const int amp = db_at(row, 2, 100);                  
    if (amp > 0) {
        ctx->ws.damage_add_pct[a.owner] += static_cast<float>(amp);
    }
    return EffectResult::kOk;
}

 
EffectResult k400_1237_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(k1237Mode + owner);        
    if (ctx->plugin_storage.count(k1237WireSkill + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(k1237WireSkill + owner, 1);
    const HostRow row = host_row(ctx, a, 1237);
    const int base = db_at(row, 3, 30);                  
    const int code = db_at(row, 4, kFatigue);            
    const int step = db_at(row, 5, 10);                  
    const int cap = db_at(row, 6, 60);                   
    if (base <= 0 || code < 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base, code, step, cap](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;                                   
            }
            if (!onstage_has_soul_mark(c, owner, 1237)) {
                return;
            }
            if (read_int(c, k1237Mode + owner) != 1) {
                return;                                   
            }
            int pct = read_int(c, k1237Ramp + owner);
            if (pct <= 0) {
                pct = base;                               
            }
            write_int(c, k1237Audit + owner, pct);        
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, 1 - owner, code, random_anomaly_duration(), owner, pct,
                ChanceSource::SoulMark);
            if (!anomaly_triggered(r)) {
                write_int(c, k1237Ramp + owner,
                          step > 0 ? std::min(pct + step, cap) : pct);    
            } else if (anomaly_triggered(r)) {
                write_int(c, k1237Ramp + owner, base);    
                write_int(c, k1237Land + owner, read_int(c, k1237Land + owner) + 1);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(1474, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k400_1474_enter,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k400_1474_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k400_1474_fmr,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k400_1474_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(1151, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k400_1151_enter,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k400_1151_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k400_1151_fmr,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k400_1151_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(1237, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k400_1237_enter,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k400_1237_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k400_1237_fmr,
                               false,  false, SoulScope::STAGE,
                               true)});
