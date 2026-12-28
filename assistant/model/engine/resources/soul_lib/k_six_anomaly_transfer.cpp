 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k1805Wire = 991805000;       
constexpr int k1805Audit = 991805010;      
constexpr int k1805Land = 991805100;       
constexpr int k1805Comp = 991805200;       
constexpr int k1805CompAttach = 991805210;   
constexpr int k1805Stamp = 991805300;      
constexpr int k1805ArmCnt = 991805310;     
constexpr int k1805Dispel = 991805320;     
constexpr int k1805CritCnt = 991805330;    

constexpr int k1668Wire = 991668000;       
constexpr int k1668Steal = 991668010;      
constexpr int k1668Mirror = 991668020;     
constexpr int k1668Drain = 991668030;      
constexpr int k1668PpZero = 991668040;     
constexpr int k1668SnapOwn = 991668050;    
constexpr int k1668SnapOpp = 991668060;    
constexpr int k1668SnapRc = 991668070;     
constexpr int k1668HealLast = 991668080;   
constexpr int k1668DmgLast = 991668090;    

 
constexpr int k1805Pool[6] = {
    static_cast<int>(AbnormalStatusId::Poison),      
    static_cast<int>(AbnormalStatusId::Burn),        
    static_cast<int>(AbnormalStatusId::Frostbite),   
    static_cast<int>(AbnormalStatusId::Paralysis),   
    static_cast<int>(AbnormalStatusId::Sleep),       
    static_cast<int>(AbnormalStatusId::Fear),        
};
constexpr int k1805PoolSize = 6;

 
constexpr int k1805CompPool[3] = {
    static_cast<int>(AbnormalStatusId::Poison),      
    static_cast<int>(AbnormalStatusId::Burn),        
    static_cast<int>(AbnormalStatusId::Frostbite),   
};
constexpr int k1805CompPoolSize = 3;

 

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

 
 
 
 

 
EffectResult k408_1805_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->apply_anomaly_checked || !g_core->stat_change
        || !g_core->attach_random_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(k1805Wire + owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(k1805Wire + owner, 1);
    const HostRow row = host_row(ctx, a, 1805);
    std::array<int, k1805PoolSize> pcts{};
    for (int i = 0; i < k1805PoolSize; ++i) {
        pcts[i] = db_at(row, i, 20);    
    }
    const int comp_boost = db_at(row, 6, 1);    
    const int comp_cnt = db_at(row, 7, 1);      
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pcts, comp_boost, comp_cnt](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked || !g_core->stat_change
                || !g_core->attach_random_anomalies) {
                return;
            }
            if (ev.actor != owner || ev.used_attribute) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1805)) {
                return;
            }
            const int opp = 1 - owner;
            if (c->getPet(opp).hp <= 0) {
                return;    
            }
             
            int landed_total = 0;
            for (int i = 0; i < k1805PoolSize; ++i) {
                write_int(c, k1805Audit + i * 10 + owner, pcts[i]);
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    c, opp, k1805Pool[i], random_anomaly_duration(), owner, pcts[i],
                    ChanceSource::SoulMark);
                if (anomaly_triggered(r)) {
                    ++landed_total;
                    write_int(c, k1805Land + i * 10 + owner,
                              read_int(c, k1805Land + i * 10 + owner) + 1);
                }
            }
            if (landed_total > 0) {
                return;    
            }
             
            boost_all_six(c, owner, comp_boost);
            write_int(c, k1805Comp + owner, read_int(c, k1805Comp + owner) + 1);
             
            if (comp_cnt > 0) {
                const std::vector<int> pool(k1805CompPool,
                                            k1805CompPool + k1805CompPoolSize);
                (void)g_core->attach_random_anomalies(c, owner, pool, comp_cnt,
                                                       100, owner,
                                                      ChanceSource::SoulMark);
                write_int(c, k1805CompAttach + owner,
                          read_int(c, k1805CompAttach + owner) + 1);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k408_1805_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1805)) {
        return EffectResult::kOk;
    }
    if (!ctx->has_any_active_abnormal_status(a.owner)) {
        return EffectResult::kOk;
    }
    write_int(ctx, k1805Stamp + a.owner, ctx->roundCount + 1);
    write_int(ctx, k1805ArmCnt + a.owner, read_int(ctx, k1805ArmCnt + a.owner) + 1);
    return EffectResult::kOk;
}

 
 
EffectResult k408_1805_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1805)) {
        return EffectResult::kOk;
    }
    const int key = k1805Stamp + a.owner;
    const int stamp = read_int(ctx, key);
    if (stamp <= 0) {
        return EffectResult::kOk;    
    }
    if (ctx->roundCount == stamp) {
        ctx->plugin_storage.erase(key);    
        if (g_core && g_core->dispel_active_anomalies) {
            const int n = g_core->dispel_active_anomalies(ctx, a.owner);
            write_int(ctx, k1805Dispel + a.owner, n);
        }
        ctx->ws.must_crit[a.owner] = true;    
        write_int(ctx, k1805CritCnt + a.owner, read_int(ctx, k1805CritCnt + a.owner) + 1);
    } else if (ctx->roundCount > stamp) {
        ctx->plugin_storage.erase(key);    
    }
    return EffectResult::kOk;
}

 
 
 
 

 
EffectResult k408_1668_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->transfer_stat_boosts || !g_core->stat_drop
        || !g_core->drain_hp || !g_core->pp_zero_slot) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(k1668Wire + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(k1668Wire + owner, 1);
    const HostRow row = host_row(ctx, a, 1668);
    const int drain_denom = db_at(row, 0, 3);    
    const int pp_cnt = db_at(row, 1, 1);         
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, drain_denom, pp_cnt](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->transfer_stat_boosts || !g_core->stat_drop
                || !g_core->drain_hp || !g_core->pp_zero_slot) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1668)) {
                return;
            }
            const int opp = 1 - owner;
            if (c->getPet(opp).hp <= 0) {
                return;    
            }
             
            bool opp_has_boost = false;
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                if (c->ability_levels[opp][i] > 0) {
                    opp_has_boost = true;
                    break;
                }
            }
            const int moved = g_core->transfer_stat_boosts(c, opp, owner);
            if (moved > 0) {
                write_int(c, k1668Steal + owner, read_int(c, k1668Steal + owner) + moved);
            }
             
            bool immune = opp_has_boost && moved == 0;    
            int mirror_landed = 0;
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                const int lv = c->ability_levels[owner][i];
                if (lv <= 0) {
                    continue;
                }
                const StatDropResult r = g_core->stat_drop(c, opp, i, lv, owner);
                if (r == StatDropResult::IMMUNE) {
                    immune = true;    
                } else if (r == StatDropResult::SUCCESS) {
                    ++mirror_landed;
                }
            }
            if (mirror_landed > 0) {
                write_int(c, k1668Mirror + owner,
                          read_int(c, k1668Mirror + owner) + mirror_landed);
            }
             
            if (immune && drain_denom > 0) {
                (void)g_core->drain_hp(c, owner, opp, drain_denom);
                write_int(c, k1668Drain + owner, read_int(c, k1668Drain + owner) + 1);
                if (pp_cnt > 0) {
                    int done = 0;
                    int guard = 0;
                    while (done < pp_cnt && guard < 100) {
                        ++guard;
                         
                        const int slot = choose_soul_range(*c, 1668, 0, owner, opp, 0, 4);
                        if (g_core->pp_zero_slot(c, opp, slot, owner)
                            == PpReduceResult::SUCCESS) {
                            ++done;
                        }
                    }
                    write_int(c, k1668PpZero + owner,
                              read_int(c, k1668PpZero + owner) + done);
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult k408_1668_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 1668)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
    int own_boost = 0;
    int opp_drop = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            ++own_boost;
        }
        if (ctx->ability_levels[opp][i] < 0) {
            ++opp_drop;
        }
    }
    write_int(ctx, k1668SnapOwn + owner, own_boost);
    write_int(ctx, k1668SnapOpp + owner, opp_drop);
    write_int(ctx, k1668SnapRc + owner, ctx->roundCount);
    return EffectResult::kOk;
}

 
EffectResult k408_1668_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1668)) {
        return EffectResult::kOk;
    }
     
    if (read_int(ctx, k1668SnapRc + owner) != ctx->roundCount) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1668);
    const int heal_per = db_at(row, 2, 60);    
    const int dmg_per = db_at(row, 3, 60);     
    const int own_boost = read_int(ctx, k1668SnapOwn + owner);
    const int opp_drop = read_int(ctx, k1668SnapOpp + owner);
    const int opp = 1 - owner;
    if (own_boost > 0 && heal_per > 0 && ctx->getPet(owner).hp > 0) {
        (void)g_core->heal_amount(ctx, owner, heal_per * own_boost);
        write_int(ctx, k1668HealLast + owner, heal_per * own_boost);
    }
    if (opp_drop > 0 && dmg_per > 0 && ctx->getPet(opp).hp > 0) {
        (void)g_core->deal_pink_damage(ctx, opp, dmg_per * opp_drop, DamageKind::FIXED,
                                       owner);
        write_int(ctx, k1668DmgLast + owner, dmg_per * opp_drop);
    }
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(1805, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k408_1805_enter,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k408_1805_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k408_1805_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});

SOUL_PROGRAM(1668, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k408_1668_enter,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k408_1668_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k408_1668_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});
