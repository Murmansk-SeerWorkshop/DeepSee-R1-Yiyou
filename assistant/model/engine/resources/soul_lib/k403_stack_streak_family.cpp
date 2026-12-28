 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k1772WireSkill = 991772000;    
constexpr int k1772Stacks = 991772010;       
constexpr int k1772AuditPct = 991772020;     
constexpr int k1772Land = 991772030;         
constexpr int k1772Fb = 991772040;           

constexpr int k1680WireTake = 991680000;     
constexpr int k1680Pend = 991680010;         
constexpr int k1680Pink = 991680020;         

constexpr int k1856WireSkill = 991856000;    
constexpr int k1856OwnLast = 991856010;      
constexpr int k1856OppLast = 991856020;      
constexpr int k1856Drain = 991856030;        
constexpr int k1856Cut = 991856040;          

 
constexpr int k1772Pool[6] = {
    static_cast<int>(AbnormalStatusId::Burn),        
    static_cast<int>(AbnormalStatusId::Frostbite),   
    static_cast<int>(AbnormalStatusId::Poison),      
    static_cast<int>(AbnormalStatusId::Paralysis),   
    static_cast<int>(AbnormalStatusId::Fear),        
    static_cast<int>(AbnormalStatusId::Sleep),       
};
constexpr int k1772PoolSize = 6;

 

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

 
 
 
void boost_all_six(BattleContext* ctx, int target, int delta) {
    if (!ctx || !g_core || !g_core->stat_change || delta == 0) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_change(ctx, target, i, delta);    
    }
}

void drop_all_six(BattleContext* ctx, int target, int amount, int actor) {
    if (!ctx || !g_core || !g_core->stat_drop || amount <= 0) {
        return;
    }
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, amount, actor);
    }
}

 
bool attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 
 
 
 
 

 
EffectResult k403_1772_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->attach_random_anomalies || !g_core->stat_drop
        || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(k1772WireSkill + owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(k1772WireSkill + owner, 1);
    const HostRow row = host_row(ctx, a, 1772);
    const int anomaly_pct = db_at(row, 1, 100);    
    const int anomaly_cnt = db_at(row, 2, 1);      
    const int fb_boost = db_at(row, 3, 1);         
    const int back_drop = db_at(row, 4, 1);        
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, anomaly_pct, anomaly_cnt, fb_boost, back_drop](BattleContext* c,
                                                               const BattleEvent& ev) {
            if (!c || !g_core || !g_core->attach_random_anomalies || !g_core->stat_drop
                || !g_core->stat_change) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;                             
            }
            if (!onstage_has_soul_mark(c, owner, 1772)) {
                return;
            }
            const int opp = 1 - owner;
            if (c->is_second_mover(owner)) {
                 
                drop_all_six(c, opp, back_drop, owner);
                return;
            }
             
             
            write_int(c, k1772AuditPct + owner, anomaly_pct);    
            const std::vector<int> pool(k1772Pool, k1772Pool + k1772PoolSize);
            const RandomAnomalyResult r = g_core->attach_random_anomalies(
                c, opp, pool, anomaly_cnt, anomaly_pct, owner, ChanceSource::SoulMark);
            if (r.landed > 0) {
                write_int(c, k1772Land + owner, read_int(c, k1772Land + owner) + 1);
                return;
            }
             
            boost_all_six(c, owner, fb_boost);
            write_int(c, k1772Fb + owner, read_int(c, k1772Fb + owner) + 1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k403_1772_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1772)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - a.owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;                        
    }
    const HostRow row = host_row(ctx, a, 1772);
    const int max_stacks = db_at(row, 0, 5);             
    if (max_stacks <= 0) {
        return EffectResult::kOk;
    }
    const int key = k1772Stacks + a.owner;
    const int cur = read_int(ctx, key);
    int next = cur + 1;
    if (next > max_stacks) {
        next = max_stacks;                               
    }
    write_int(ctx, key, next);
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k403_1680_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(k1680WireTake + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(k1680WireTake + owner, 1);
    const HostRow row = host_row(ctx, a, 1680);
    const int gate = db_at(row, 2, 6);                   
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, gate](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (ev.target != owner || ev.actor == owner || ev.amount <= 0
                || !attack_damage_event(ev)) {
                return;                                  
            }
            if (!onstage_has_soul_mark(c, owner, 1680)) {
                return;
            }
             
            const int sum = c->ability_levels[owner][2] + c->ability_levels[owner][3];
            if (sum < gate) {
                return;                                  
            }
            write_int(c, k1680Pend + owner, c->roundCount);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k403_1680_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1680)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1680);
    const int def_up = db_at(row, 0, 1);                 
    const int spdef_up = db_at(row, 1, 1);               
    if (def_up != 0) {
        (void)g_core->stat_change(ctx, owner,  2, def_up);
    }
    if (spdef_up != 0) {
        (void)g_core->stat_change(ctx, owner,  3, spdef_up);
    }
    return EffectResult::kOk;
}

 
EffectResult k403_1680_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1680)) {
        return EffectResult::kOk;
    }
    const int key = k1680Pend + owner;
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second, -1) != ctx->roundCount) {
        return EffectResult::kOk;                        
    }
    ctx->plugin_storage.erase(it);                       
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;                        
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1680);
    const int pct = db_at(row, 3, 30);                   
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    const int amount = resolve_pet_max_hp(ctx->getPet(owner)) * pct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    write_int(ctx, k1680Pink + owner, read_int(ctx, k1680Pink + owner) + 1);
    return EffectResult::kOk;
}

 
 
 
 

EffectResult k403_1856_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_reduce || !g_core->pp_restore
        || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(k1856WireSkill + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(k1856WireSkill + owner, 1);
    const HostRow row = host_row(ctx, a, 1856);
    const int pp_cut = db_at(row, 0, 1);                 
    const int drain_denom = db_at(row, 1, 3);            
    const int pp_up = db_at(row, 2, 1);                  
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pp_cut, drain_denom, pp_up](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->pp_reduce || !g_core->pp_restore
                || !g_core->deal_pink_damage || !g_core->heal_amount) {
                return;
            }
            if (ev.actor != owner && ev.actor != 1 - owner) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 1856)) {
                return;
            }
             
             
            const int type = c->ws.skill_type_view[ev.actor];
            if (ev.actor == 1 - owner) {
                 
                const int key = k1856OppLast + owner;
                const int last = read_int(c, key);
                const bool has_last = c->plugin_storage.count(key) > 0;
                if (has_last && last >= 0 && last == type && pp_cut > 0) {
                    (void)g_core->pp_reduce(c, 1 - owner, pp_cut);
                    write_int(c, k1856Cut + owner, read_int(c, k1856Cut + owner) + 1);
                }
                write_int(c, key, type);    
                return;
            }
             
            const int key = k1856OwnLast + owner;
            const int last = read_int(c, key);
            const bool has_last = c->plugin_storage.count(key) > 0;
            if (has_last && last >= 0 && last == type) {
                const int opp = 1 - owner;
                ElfPet& foe = c->getPet(opp);
                if (drain_denom > 0 && foe.hp > 0) {
                    const int drain = resolve_pet_max_hp(foe) / drain_denom;
                    if (drain > 0) {
                        (void)absorb_hp::take(c, owner, opp, drain, DamageKind::PERCENT_VALUE);
                        write_int(c, k1856Drain + owner,
                                  read_int(c, k1856Drain + owner) + 1);
                    }
                }
                if (pp_up > 0) {
                    (void)g_core->pp_restore(c, owner, pp_up,  false);
                }
            }
            write_int(c, key, type);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(1772, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k403_1772_enter,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k403_1772_round_start,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(1680, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k403_1680_enter,
                               false,  true, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k403_1680_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k403_1680_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(1856, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k403_1856_enter,
                               false,  true, SoulScope::STAGE,
                               true)});
