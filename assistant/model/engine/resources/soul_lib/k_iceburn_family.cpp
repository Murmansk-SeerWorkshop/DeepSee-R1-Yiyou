 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kIcebound = static_cast<int>(AbnormalStatusId::Icebound);       
constexpr int kIncinerate = static_cast<int>(AbnormalStatusId::Incinerate);   
constexpr int kBurn = static_cast<int>(AbnormalStatusId::Burn);               
constexpr int kFear = static_cast<int>(AbnormalStatusId::Fear);               

 
constexpr int k698WireBase = 993950000;     
constexpr int k698AuditBase = 993951000;    
constexpr int k698StatBase = 993951010;     
constexpr int k881AuditBase = 993952000;    
constexpr int k881StatBase = 993952010;     
constexpr int k881PendBase = 993952020;     
constexpr int k881WireBase = 993952030;     
constexpr int k1126RampBase = 993953000;    
constexpr int k1126AuditBase = 993953010;   
constexpr int k1126StatBase = 993953020;    
constexpr int k1126PendBase = 993953030;    
constexpr int k1126WireBase = 993953040;    
constexpr int k1218ModeBase = 993954000;    
constexpr int k1218WireBase = 993954030;    
constexpr int k1218AuditBase = 993954010;   
constexpr int k1218StatBase = 993954020;    
constexpr int k1258DodgePctBase = 993955000;   
constexpr int k1258DodgeHitBase = 993955010;   
constexpr int k1258DodgeStatBase = 993955020;  
constexpr int k1258IceAuditBase = 993955030;   
constexpr int k1258IceStatBase = 993955040;    
constexpr int k1258WireBase = 993955050;       
constexpr int k1394IncAuditBase = 993956000;   
constexpr int k1394IncStatBase = 993956010;    
constexpr int k1394BurnAuditBase = 993956020;  
constexpr int k1394BurnStatBase = 993956030;   
constexpr int k1394Wire1Base = 993956040;      
constexpr int k1394Wire2Base = 993956050;      
constexpr int k1676SelfAuditBase = 993957000;  
constexpr int k1676SelfStatBase = 993957010;   
constexpr int k1676SelfPendBase = 993957020;   
constexpr int k1676OppAuditBase = 993957030;   
constexpr int k1676OppStatBase = 993957040;    
constexpr int k1676OppPendBase = 993957050;    
constexpr int k1676WireBase = 993957060;       

constexpr int kEpochBase = 993958000;       

 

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

 
 
bool ticket_armed_this_epoch(BattleContext* ctx, int key, int owner) {
    const int epoch = ctx->pipeline_valid_id[owner];
    const auto it = ctx->plugin_storage.find(key);
    if (it != ctx->plugin_storage.end() && any_int_or(it->second, -1) == epoch) {
        return true;
    }
    ctx->plugin_storage[key] = epoch;
    return false;
}

 
bool watcher_wired(BattleContext* ctx, int key) {
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
int boost_slot_count(BattleContext* ctx, int side) {
    int n = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            ++n;
        }
    }
    return n;
}

bool attack_damage_state(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
}

 
ApplyAnomalyResult declare_anomaly(BattleContext* ctx, int target, int anomaly_id,
                                   int actor, int pct, int audit_key, int stat_key) {
    write_int(ctx, audit_key, pct);
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, anomaly_id, random_anomaly_duration(), actor, pct,
        ChanceSource::SoulMark);
    if (anomaly_landed(r) && stat_key > 0) {
        write_int(ctx, stat_key, read_int(ctx, stat_key) + 1);
    }
    return r;
}

 
 

EffectResult k395_698_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 698);
    const int base = db_at(row, 0, -1);
    const int code = db_at(row, 1, kIcebound);    
    const int step = db_at(row, 2, -1);
    if (base <= 0 || step < 0 || code < 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, k698WireBase + owner)) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base, code, step](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 698)) {
                return;
            }
            const int opp = 1 - owner;
            const int pct = base + step * boost_slot_count(wctx, opp);
            declare_anomaly(wctx, opp, code, owner, pct, k698AuditBase + owner,
                            k698StatBase + owner);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 

void consume_preempt_pending(BattleContext* ctx, int owner, int pend_key) {
    const int amount = read_int(ctx, pend_key);
    if (amount == 0) {
        return;
    }
    ctx->plugin_storage.erase(pend_key);
    if (amount > 0) {
        ctx->ws.preemptive_level[owner] += amount;
    }
}

 

EffectResult k395_881_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 881);
    const int pct = db_at(row, 0, -1);
    const int preempt = db_at(row, 2, -1);
    if (pct <= 0 || preempt < 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, k881WireBase + owner)) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct, preempt](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 881)) {
                return;
            }
            if (wctx->is_second_mover(owner)) {
                write_int(wctx, k881PendBase + owner, preempt);
                return;
            }
            const ApplyAnomalyResult r = declare_anomaly(
                wctx, 1 - owner, kIcebound, owner, pct, k881AuditBase + owner,
                k881StatBase + owner);
            if (!anomaly_triggered(r)) {
                write_int(wctx, k881PendBase + owner, preempt);    
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult k395_881_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    consume_preempt_pending(ctx, a.owner, k881PendBase + a.owner);
    return EffectResult::kOk;
}

 

EffectResult k395_1126_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 1126);
    const int base = db_at(row, 0, -1);
    const int step = db_at(row, 1, -1);
    const int cap = db_at(row, 2, -1);
    const int preempt = db_at(row, 3, 1);    
    if (base <= 0 || step <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, k1126WireBase + owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base, step, cap, preempt](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.actor != owner || !onstage_has_soul_mark(wctx, owner, 1126)) {
                return;
            }
            if (ev.used_attribute) {
                 
                write_int(wctx, k1126PendBase + owner, preempt);
                return;
            }
             
            int pct = read_int(wctx, k1126RampBase + owner);
            if (pct <= 0) {
                pct = base;    
            }
            const ApplyAnomalyResult r = declare_anomaly(
                wctx, 1 - owner, kIcebound, owner, pct, k1126AuditBase + owner,
                k1126StatBase + owner);
            if (!anomaly_triggered(r)) {
                write_int(wctx, k1126RampBase + owner,
                          std::min(pct + step, cap));    
            } else if (anomaly_triggered(r)) {
                write_int(wctx, k1126RampBase + owner, base);    
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult k395_1126_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    consume_preempt_pending(ctx, a.owner, k1126PendBase + a.owner);
    return EffectResult::kOk;
}

 

EffectResult k395_1218_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects
        || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 1218);
    const int pct = db_at(row, 0, -1);
    const int code = db_at(row, 1, kIncinerate);    
    const int reduce = db_at(row, 3, -1);
    if (pct <= 0 || code < 0) {
        return EffectResult::kOk;
    }
     
    if (!watcher_wired(ctx, k1218WireBase + owner)) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner, pct, code](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || !g_core || !g_core->apply_anomaly_checked
                    || !g_core->break_round_effects) {
                    return;
                }
                if (ev.target != owner || ev.amount <= 0 || !attack_damage_state(ev)) {
                    return;    
                }
                if (!onstage_has_soul_mark(wctx, owner, 1218)) {
                    return;
                }
                const ApplyAnomalyResult r = declare_anomaly(
                    wctx, 1 - owner, code, owner, pct, k1218AuditBase + owner,
                    k1218StatBase + owner);
                if (!anomaly_triggered(r)) {
                    (void)g_core->break_round_effects(wctx, 1 - owner);    
                }
            },
            WatcherScope::TEAM);
    }
     
    if (reduce > 0 && !ticket_armed_this_epoch(ctx, kEpochBase + owner, owner)) {
        ctx->register_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [owner, reduce](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                if (read_int(c, k1218ModeBase + owner) != 1) {
                    return;    
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, 1218)) {
                    return;
                }
                d.reduce_general(reduce);
            });
    }
    return EffectResult::kOk;
}

EffectResult k395_1218_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, 1218)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int low = ctx->getPet(owner).hp < ctx->getPet(1 - owner).hp ? 1 : 0;
    write_int(ctx, k1218ModeBase + owner, low);    
    return EffectResult::kOk;
}

EffectResult k395_1218_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 ||
        !onstage_has_soul_mark(ctx, a.owner, 1218)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (read_int(ctx, k1218ModeBase + owner) == 1) {
        const HostRow row = host_row(ctx, a, 1218);
        const int amp = db_at(row, 2, 0);
        if (amp > 0) {
            ctx->ws.damage_add_pct[owner] += amp;    
        }
    }
    return EffectResult::kOk;
}

 

EffectResult k395_1258_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 1258);
    const int dodge = db_at(row, 0, -1);
    const int ice = db_at(row, 1, -1);
    const int code = db_at(row, 2, kIcebound);    
    if (dodge <= 0 || ice <= 0 || code < 0) {
        return EffectResult::kOk;
    }
     
    if (!ticket_armed_this_epoch(ctx, kEpochBase + 100 + owner, owner)) {
        ctx->register_damage_effect(
            DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
            [owner, dodge](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, 1258)) {
                    return;
                }
                const int opp = 1 - owner;
                const bool low = c->getPet(owner).hp < c->getPet(opp).hp;    
                const int pct = low ? dodge * 2 : dodge;
                write_int(c, k1258DodgePctBase + owner, pct);
                const bool landed = roll_soul_percent(*c, 1258, 0, owner, owner, pct);
                write_int(c, k1258DodgeHitBase + owner, landed ? 1 : 0);
                if (landed) {
                    write_int(c, k1258DodgeStatBase + owner,
                              read_int(c, k1258DodgeStatBase + owner) + 1);
                    d.base = 0;    
                    d.afterAdd = 0;
                    d.afterMul = 0;
                    d.final = 0;
                    d.addPct = 0;
                    d.mulCoef = 0.0;
                }
            });
    }
     
    if (!watcher_wired(ctx, k1258WireBase + owner)) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner, ice, code](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.actor != owner || ev.used_attribute) {
                    return;
                }
                if (!onstage_has_soul_mark(wctx, owner, 1258)) {
                    return;
                }
                const int opp = 1 - owner;
                const bool low = wctx->getPet(owner).hp < wctx->getPet(opp).hp;
                declare_anomaly(wctx, opp, code, owner, low ? ice * 2 : ice,
                                k1258IceAuditBase + owner, k1258IceStatBase + owner);
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 

EffectResult k395_1394_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 1394);
    const int inc = db_at(row, 0, -1);
    const int burn = db_at(row, 1, -1);
    if (inc <= 0 || burn <= 0) {
        return EffectResult::kOk;
    }
    if (!watcher_wired(ctx, k1394Wire1Base + owner)) {
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner, inc](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.actor != owner || ev.used_attribute) {
                    return;
                }
                if (!onstage_has_soul_mark(wctx, owner, 1394)) {
                    return;
                }
                const int opp = 1 - owner;
                const bool low = wctx->getPet(owner).hp < wctx->getPet(opp).hp;
                declare_anomaly(wctx, opp, kIncinerate, owner, low ? inc * 2 : inc,
                                k1394IncAuditBase + owner, k1394IncStatBase + owner);
            },
            WatcherScope::TEAM);
    }
    if (!watcher_wired(ctx, k1394Wire2Base + owner)) {
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner, burn](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                    return;
                }
                if (ev.target != owner || ev.amount <= 0 || !attack_damage_state(ev)) {
                    return;
                }
                if (ev.actor != 1 - owner) {
                    return;    
                }
                if (!onstage_has_soul_mark(wctx, owner, 1394)) {
                    return;
                }
                const int opp = 1 - owner;
                const bool low = wctx->getPet(owner).hp < wctx->getPet(opp).hp;
                declare_anomaly(wctx, opp, kBurn, owner, low ? burn * 2 : burn,
                                k1394BurnAuditBase + owner, k1394BurnStatBase + owner);
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 

EffectResult k395_1676_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const HostRow row = host_row(ctx, a, 1676);
    const int ice_pct = db_at(row, 0, -1);
    const int ice_preempt = db_at(row, 2, -1);
    const int fear_pct = db_at(row, 3, -1);
    const int fear_preempt = db_at(row, 5, -1);
    if (ice_pct <= 0 || ice_preempt < 0 || fear_pct <= 0 || fear_preempt < 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, k1676WireBase + owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, ice_pct, ice_preempt, fear_pct, fear_preempt](BattleContext* wctx,
                                                              const BattleEvent& ev) {
            if (!wctx || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 1676)) {
                return;
            }
            const int opp = 1 - owner;
            if (ev.actor == owner && !wctx->is_second_mover(owner)) {
                 
                const ApplyAnomalyResult r = declare_anomaly(
                    wctx, opp, kIcebound, owner, ice_pct, k1676SelfAuditBase + owner,
                    k1676SelfStatBase + owner);
                if (!anomaly_triggered(r)) {
                    write_int(wctx, k1676SelfPendBase + owner, ice_preempt);
                }
                return;
            }
            if (ev.actor == opp && !wctx->is_second_mover(opp)) {
                 
                const ApplyAnomalyResult r = declare_anomaly(
                    wctx, opp, kFear, owner, fear_pct, k1676OppAuditBase + owner,
                    k1676OppStatBase + owner);
                if (!anomaly_triggered(r)) {
                    write_int(wctx, k1676OppPendBase + owner, fear_preempt);
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult k395_1676_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
     
    const int own_pend = read_int(ctx, k1676SelfPendBase + owner);
    if (own_pend != 0) {
        if (onstage_has_soul_mark(ctx, owner, 1676)) {
            ctx->plugin_storage.erase(k1676SelfPendBase + owner);
            ctx->ws.preemptive_level[owner] += own_pend;
        }
    }
    const int opp_pend = read_int(ctx, k1676OppPendBase + owner);
    if (opp_pend != 0) {
        if (ctx->getPet(opp).hp > 0 && ctx->on_stage[opp] >= 0) {
            ctx->plugin_storage.erase(k1676OppPendBase + owner);
            ctx->ws.preemptive_level[opp] -= opp_pend;
        }
    }
    return EffectResult::kOk;
}

}   

 
 

SOUL_PROGRAM(698, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_698_arm,
                    false,  true, SoulScope::STAGE,
                    true)});

SOUL_PROGRAM(881, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_881_arm,
                    false,  true, SoulScope::STAGE,
                    true),
                   SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k395_881_fmr,
                    false,  false, SoulScope::STAGE,
                    true)});

SOUL_PROGRAM(1126, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_1126_arm,
                     false,  true, SoulScope::STAGE,
                     true),
                    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k395_1126_fmr,
                     false,  false, SoulScope::STAGE,
                     true)});

SOUL_PROGRAM(1218, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_1218_arm,
                     false,  true, SoulScope::STAGE,
                     true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k395_1218_round_start,
                     false,  false, SoulScope::STAGE,
                     true),
                    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k395_1218_fmr,
                     false,  false, SoulScope::STAGE,
                     true)});

SOUL_PROGRAM(1258, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_1258_arm,
                     false,  true, SoulScope::STAGE,
                     true)});

SOUL_PROGRAM(1394, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_1394_arm,
                     false,  true, SoulScope::STAGE,
                     true)});

SOUL_PROGRAM(1676, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k395_1676_arm,
                     false,  true, SoulScope::STAGE,
                     true),
                    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k395_1676_fmr,
                     false,  false, SoulScope::STAGE,
                     true)});
