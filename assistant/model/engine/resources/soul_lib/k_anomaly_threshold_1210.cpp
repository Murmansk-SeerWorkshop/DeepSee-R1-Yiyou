 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <entities/skills.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1210;
constexpr int kWiredBase = 990366000;     
constexpr int kReduceFlagBase = 990366500;   
constexpr int kAuditPctBase = 990366800;     

 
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

bool watcher_wired(BattleContext* ctx, int owner) {
    const int key = kWiredBase + kMarkId * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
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

 
 
void drop_all_six(BattleContext* ctx, int target, int actor) {
    if (!ctx || !g_core || !g_core->stat_drop) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i,  1, actor);
    }
}

 
EffectResult k1210_arm(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || watcher_wired(ctx, owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int anomaly_pct = db_at(row, 0, -1);
    const int anomaly_code = db_at(row, 1, -1);
    const int threshold = db_at(row, 2, 0);
    const int drop_on = db_at(row, 3, 0);
    const int reduce_on = db_at(row, 4, 0);
    const int reduce_pct = db_at(row, 5, 0);
    const int opp = 1 - owner;

     
    if (anomaly_pct > 0 && anomaly_code >= 0) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
             false,
            [owner, anomaly_pct, anomaly_code](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.actor != owner) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, kMarkId) || !g_core
                    || !g_core->apply_anomaly_checked) {
                    return;
                }
                const ApplyAnomalyResult res = g_core->apply_anomaly_checked(
                    c, 1 - owner, anomaly_code, random_anomaly_duration(), owner,
                    anomaly_pct, ChanceSource::SoulMark);
                 
                c->plugin_storage[kAuditPctBase + owner * 2] = anomaly_pct;
                c->plugin_storage[kAuditPctBase + owner * 2 + 1] = static_cast<int>(res);
            },
            WatcherScope::TEAM);
    }

     
    if (threshold > 0) {
        ctx->register_default_damage_effect(
            DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
            [owner, threshold](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (bucket_owner != owner || d.defenderId != bucket_owner || !d.isRed
                    || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                    return;
                }
                if (d.final < threshold) {
                    d.base = 0;
                    d.afterAdd = 0;
                    d.afterMul = 0;
                    d.final = 0;
                    d.addPct = 0;
                    d.mulCoef = 0.0;
                }
            });
    }

     
    if (threshold > 0 && (drop_on > 0 || (reduce_on > 0 && reduce_pct > 0))) {
        ctx->register_default_damage_effect(
            DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
            [owner, threshold, drop_on, reduce_on, reduce_pct](BattleContext* c,
                                                               int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (bucket_owner != owner || d.defenderId != bucket_owner || !d.isRed
                    || d.final <= 0) {
                    return;
                }
                if (d.attackerId != 1 - owner) {
                    return;    
                }
                if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                    return;
                }
                if (d.final > threshold) {
                    if (drop_on > 0) {
                        drop_all_six(c, 1 - owner, owner);
                    }
                    if (reduce_on > 0 && reduce_pct > 0) {
                        c->plugin_storage[kReduceFlagBase + owner] = 1;
                    }
                }
            });
    }

     
    if (reduce_on > 0 && reduce_pct > 0) {
        ctx->register_default_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [owner, reduce_pct](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (bucket_owner != owner || d.defenderId != bucket_owner || !d.isRed
                    || d.final <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                    return;
                }
                auto it = c->plugin_storage.find(kReduceFlagBase + owner);
                if (it == c->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
                    return;
                }
                c->plugin_storage.erase(it);    
                d.reduce_general(reduce_pct);
            });
    }
    return EffectResult::kOk;
}

 
EffectResult k1210_round_end_drop(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    if (db_at(row, 2, 0) > 0) {
        return EffectResult::kOk;    
    }
    if (db_at(row, 3, 0) <= 0) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - owner;
    if (!executed_skill_this_round(ctx, opp)) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_is_attack(ctx, opp)) {
        return EffectResult::kOk;    
    }
    drop_all_six(ctx, opp, owner);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1210_arm,
                              false,  true),
                       SOUL_NODE(State::BATTLE_ROUND_END, &k1210_round_end_drop,
                              false,  false, SoulScope::STAGE,
                              false)});
