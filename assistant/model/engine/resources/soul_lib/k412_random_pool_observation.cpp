 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark2514 = 2514;
constexpr int kMark2520 = 2520;

constexpr int kOwnerStride = 16;    

 
constexpr int k2514Base = 1025140000;
constexpr int k2514Wired = 0;       
constexpr int k2514Ledger = 1;      
constexpr int k2514MaskAudit = 2;   
constexpr int k2514Until0 = 3;      
constexpr int k2514SidHeal = 9;     
constexpr int k2514SidStat = 10;    

constexpr int k2520Base = 1025200000;
constexpr int k2520Wired = 0;         
constexpr int k2520Obs = 1;           
constexpr int k2520ObsUsed = 2;       
constexpr int k2520RecAnom = 3;       
constexpr int k2520RecRound = 4;      
 
constexpr int kObsAnomaly = k2520Base + 5;
constexpr int kObsType = k2520Base + 6;

 
constexpr int k2514SidHealBase = 990251410;
constexpr int k2514SidStatBase = 990251440;

 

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

 

 
inline int until_key(int base_owner, int item) {
    return base_owner + k2514Until0 + item;
}

 
inline bool window_active(BattleContext* ctx, int base_owner, int item) {
    const int until = read_int(ctx, until_key(base_owner, item));
    return until > 0 && until >= ctx->roundCount;
}

 
 
void apply_pool_item(BattleContext* ctx, int owner, int item, int reduce_pct,
                     int ticket_duration) {
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    const int base = k2514Base + owner * kOwnerStride;
    switch (item) {
        case 0:    
            ctx->ws.must_crit[owner] = true;
            break;
        case 1: {   
            if (!g_core) {
                break;
            }
            const int sid = read_int(ctx, base + k2514SidHeal);
            const int new_sid = ctx->grant_immunity(
                 1 - owner, ImmunityType::HEAL_BLOCK, coverage_all(),
                 0,  ticket_duration,
                 sid,  false, EffectScope::TEAM,
                 0,  kMark2514, ImmunityTier::Modern);
            write_int(ctx, base + k2514SidHeal, new_sid);
            break;
        }
        case 3: {   
            const int sid = read_int(ctx, base + k2514SidStat);
            const int new_sid = ctx->grant_immunity(
                 owner, ImmunityType::STAT_CLEAR, coverage_all(),
                 0,  ticket_duration,
                 sid,  false, EffectScope::TEAM,
                 0,  kMark2514, ImmunityTier::Modern);
            write_int(ctx, base + k2514SidStat, new_sid);
            break;
        }
        case 4: {   
            int(&reduce)[4] = ctx->ws.damage_reduce_add[owner];
            for (int i = 0; i < 4; ++i) {
                if (reduce[i] == 0) {
                    reduce[i] = reduce_pct;
                    break;
                }
            }
            break;
        }
        default:
            break;    
    }
}

 
 
 
EffectResult k412_2514_pierce_tick(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark2514)) {
        return EffectResult::kOk;
    }
    if (!window_active(ctx, k2514Base + owner * kOwnerStride,  2)) {
        return EffectResult::kOk;
    }
    ctx->ws.boost_pierced[1 - owner] = true;
    return EffectResult::kOk;
}

 
EffectResult k412_2514_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark2514)) {
        return EffectResult::kOk;
    }
    const int base = k2514Base + owner * kOwnerStride;
    const int reduce_pct = live_db_at(live_row_db(ctx, owner, kMark2514), 2, 30);
    for (int item = 0; item <= 5; ++item) {
        if (window_active(ctx, base, item)) {
            apply_pool_item(ctx, owner, item, reduce_pct,  1);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k412_2514_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark2514)) {
        return EffectResult::kOk;
    }
    const int base = k2514Base + owner * kOwnerStride;
    if (!window_active(ctx, base, 5)) {
        return EffectResult::kOk;
    }
    const int heal = live_db_at(live_row_db(ctx, owner, kMark2514), 3, 300);
    if (heal > 0 && ctx->getPet(owner).hp > 0) {
        (void)g_core->heal_amount(ctx, owner, heal);
    }
    return EffectResult::kOk;
}

 
 
EffectResult k412_2514_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k2514Base + owner * kOwnerStride;
    erase_int(ctx, base + k2514Ledger);    
    if (read_int(ctx, base + k2514Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k2514Wired, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (ev.actor != owner) {
                return;    
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark2514)) {
                return;
            }
            const std::vector<int>* db = live_row_db(c, owner, kMark2514);
            const int count = live_db_at(db, 0, 1);       
            const int reduce_pct = live_db_at(db, 2, 30);   
            if (count <= 0) {
                return;
            }
            const int base = k2514Base + owner * kOwnerStride;
             
            bool picked[6] = {false, false, false, false, false, false};
            int picked_count = 0;
            for (int tries = 0; tries < 256 && picked_count < count; ++tries) {
                const int idx = choose_soul_range(*c, kMark2514, 0, owner, owner, 0, 5);
                if (picked[idx]) {
                    continue;
                }
                picked[idx] = true;
                ++picked_count;
            }
             
            for (int idx = 0; picked_count < count && idx < 6; ++idx) {
                if (!picked[idx]) {
                    picked[idx] = true;
                    ++picked_count;
                }
            }
             
             
            int mask = 0;
            for (int item = 0; item < 6; ++item) {
                if (!picked[item]) {
                    continue;
                }
                mask |= (1 << item);
                write_int(c, until_key(base, item), c->roundCount + 1);
                apply_pool_item(c, owner, item, reduce_pct,  2);
            }
            write_int(c, base + k2514MaskAudit, mask);    
            write_int(c, base + k2514Ledger,
                      read_int(c, base + k2514Ledger) + 1);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

 
bool foe_executed_this_round(const BattleContext* ctx, int opp) {
    if (!ctx || opp < 0 || opp > 1) {
        return false;
    }
    return ctx->skill_use_seq[opp] > ctx->ws.skill_use_seq_round_start[opp];
}

 
 
 
int used_skill_type(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return -1;
    }
    if (ctx->roundChoice[side][0] != 1  ) {
        return -1;
    }
    const int idx = ctx->roundChoice[side][1];
    if (idx < 0 || idx >= 5) {
        return -1;
    }
    return static_cast<int>(ctx->getPet(side).skills[idx].type);
}

 
 
EffectResult k412_2520_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int base = k2520Base + owner * kOwnerStride;
    if (ctx->currentState == State::OPERATION_ENTER_EXIT_STAGE && read_int(ctx, base + k2520ObsUsed) == 0) {
        write_int(ctx, base + k2520Obs, 1);    
    }
    if (read_int(ctx, base + k2520Wired) == 1) {
        return EffectResult::kOk;
    }
    write_int(ctx, base + k2520Wired, 1);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_HP_EXHAUSTED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->revive_pet || !g_core->clear_stat_boosts
                || !g_core->break_round_effects) {
                return;
            }
            if (ev.target != owner) {
                return;
            }
            if (c->is_boss_challenge) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, kMark2520)) {
                return;
            }
            const int base = k2520Base + owner * kOwnerStride;
            if (read_int(c, base + k2520Obs) != 1) {
                return;    
            }
            write_int(c, base + k2520Obs, 0);        
            write_int(c, base + k2520ObsUsed, 1);
            const int opp = c->opponent(owner);
            g_core->clear_stat_boosts(c, opp);        
            g_core->break_round_effects(c, opp);      
            const int slot = c->on_stage[owner];
            if (slot >= 0 && slot <= 5) {
                (void)g_core->revive_pet(c, owner, slot,
                                         resolve_pet_max_hp(c->getPet(owner)));
            }
        },
        WatcherScope::TEAM);
     
    ctx->event_center_.register_watcher(EventType::EVENT_SKILL_USED, owner, ctx->roundCount, 0, false,
        [owner, base](BattleContext* c, const BattleEvent& e) {
            if (e.actor != owner || !onstage_has_soul_mark(c, owner, kMark2520)
                || read_int(c, base + k2520Obs) != 1 || foe_executed_this_round(c, 1-owner)) return;
            auto& data = c->getPet(owner).on_stage_storage;
            data.try_emplace(kObsType, int(c->ws.skill_type_view[owner]) + 1);
        }, WatcherScope::TEAM);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_APPLIED, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->has_active_anomaly) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMark2520)) return;
            const int base = k2520Base + owner * kOwnerStride;
            if (read_int(c, base + k2520RecRound) == c->roundCount
                && read_int(c, base + k2520RecAnom) > 0) return;
            if (ev.target != owner) {
                if (ev.target == 1-owner && read_int(c, base+k2520Obs) == 1)
                    c->getPet(owner).on_stage_storage.try_emplace(kObsAnomaly, ev.amount+1);
                return;
            }
            int anomaly = ev.amount;
            if (anomaly == 0
                && !g_core->has_active_anomaly(c, owner,
                                               static_cast<int>(AbnormalStatusId::Paralysis))
                && g_core->has_active_anomaly(c, owner,
                                              static_cast<int>(AbnormalStatusId::Burn))) {
                anomaly = static_cast<int>(AbnormalStatusId::Burn);    
            }
            write_int(c, base + k2520RecAnom, anomaly + 1);    
            write_int(c, base + k2520RecRound, c->roundCount);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult k412_2520_on_skill_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark2520)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const int base = k2520Base + owner * kOwnerStride;
    const int opp = 1 - owner;
    const int rec_plus = read_int(ctx, base + k2520RecAnom);
    const int rec_round = read_int(ctx, base + k2520RecRound);
    const bool observing = read_int(ctx, base + k2520Obs) == 1;
    auto& data = ctx->getPet(owner).on_stage_storage;
    auto saved = [&](int key) {
        auto it = data.find(key);
        return observing && it != data.end() ? any_int_or(it->second) - 1 : -1;
    };
    const int rec_anomaly = rec_plus > 0 && rec_round == ctx->roundCount
        ? rec_plus - 1 : saved(kObsAnomaly);
     
     
     
    const int foe_type = used_skill_type(ctx, opp);
    const bool acted=foe_executed_this_round(ctx,opp);
    const int recorded=saved(kObsType);
    const int rec_type = acted ? (saved(kObsAnomaly)>=0 && recorded>=0 ? recorded : foe_type)
                               : (foe_type<0 ? recorded : -1);
     
     
    const int own_type = used_skill_type(ctx, owner);
    if (rec_anomaly < 0 || rec_type < 0 || own_type < 0 || rec_type != own_type) {
        return EffectResult::kOk;
    }
    const auto result=g_core->apply_anomaly_checked(
        ctx, opp, rec_anomaly, random_anomaly_duration(), owner,
         100, ChanceSource::SoulMark);
    if (!anomaly_triggered(result)) {
         
        (void)g_core->apply_anomaly_checked(
            ctx, owner, static_cast<int>(AbnormalStatusId::Stasis),
            random_anomaly_duration(), owner,  100,
            ChanceSource::SoulMark);
    }
    return EffectResult::kOk;
}

 
EffectResult observation_bonus(BattleContext* c,const SoulNodeArgs& a){
    int s=a.owner;
    if(!onstage_has_soul_mark(c,s,2520)||c->getPet(s).hp<=0)return EffectResult::kOk;
    const auto& row=c->getPet(s).soulMark.args.owned_int_args;
    if(row.size()<5||row[2]<=0)return EffectResult::kOk;
    if(c->has_any_active_abnormal_status(1-s)){
        g_core->stat_change(c,s,1,row[4]);
        g_core->stat_change(c,s,4,row[4]);
        c->event_center_.register_watcher(EventType::EVENT_SKILL_USED,s,c->roundCount+1,1,false,
            [s,pct=row[0],next=c->roundCount+1](BattleContext* b,const BattleEvent& e){
                if(e.actor==s&&b->roundCount==next)
                    g_core->deal_pink_damage(b,1-s,b->getPet(s).numericalBase[NumericalPropertyIndex::SPECIAL_ATTACK]*pct/100,
                                             DamageKind::PERCENT_VALUE,s);
            },WatcherScope::ON_STAGE,c->watcher_valid_id[s],2520);
    }else{
        g_core->heal_amount(c,s,resolve_pet_max_hp(c->getPet(s))*row[1]/row[2]);
        if(row[3])write_int(c,992520800+s,c->roundCount+1);
    }
    return EffectResult::kOk;
}
EffectResult observation_priority(BattleContext* c,const SoulNodeArgs& a){
    if(c->plugin_storage.contains(992520800+a.owner)&&read_int(c,992520800+a.owner)==c->roundCount)++c->ws.preemptive_level[a.owner];
    erase_int(c,992520800+a.owner);
    return EffectResult::kOk;
}

 
 
EffectResult k412_2520_round_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !g_core
        || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (!onstage_has_soul_mark(ctx, owner, kMark2520)) {
        return EffectResult::kOk;
    }
    const int base = k2520Base + owner * kOwnerStride;
    const int rec_plus = read_int(ctx, base + k2520RecAnom);
    const int rec_round = read_int(ctx, base + k2520RecRound);
    if (rec_plus > 0 && rec_round == ctx->roundCount && ctx->getPet(owner).hp > 0) {
        (void)g_core->dispel_active_anomalies(ctx, owner);
    }
    erase_int(ctx, base + k2520RecAnom);     
    erase_int(ctx, base + k2520RecRound);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMark2514, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k412_2514_enter,
                               false,  true, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_ROUND_START, &k412_2514_round_start,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &k412_2514_round_end,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &k412_2514_pierce_tick,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_SECOND_BEFORE_SKILL_HIT, &k412_2514_pierce_tick,
                               false,  false, SoulScope::STAGE,
                               true)});
SOUL_PROGRAM(kMark2520, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k412_2520_enter,
                               false,  true, SoulScope::ROSTER,
                               true),
                         SOUL_NODE(State::BATTLE_FIRST_ON_SKILL_HIT, &k412_2520_on_skill_hit,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_SECOND_ON_SKILL_HIT, &k412_2520_on_skill_hit,
                               false,  false, SoulScope::STAGE,
                               true),
                         SOUL_NODE(State::BATTLE_ROUND_END, &observation_bonus,false,false,SoulScope::STAGE,true),
                         SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT,&observation_priority,false,false,SoulScope::STAGE,true),
                         SOUL_NODE(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &k412_2520_round_end,
                               false,  false, SoulScope::STAGE,
                               true)});
