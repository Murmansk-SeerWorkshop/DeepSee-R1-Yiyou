 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

#include <array>

namespace {

 
constexpr int k274Audit = 992740000;     
constexpr int k274ImmCnt = 992740010;    
constexpr int k274Wire = 992740020;      

constexpr int k748StealCnt = 997480000;   

constexpr int k764SealCnt = 997640000;    
constexpr int k764GateAmp = 997640010;    
constexpr int k764WireTake = 997640020;   

 
constexpr int k274ImmuneTicket = 274 * 10 + 1;    
constexpr int k748ImmuneTicket = 748 * 10 + 1;    
 
constexpr int k764SealHandle = 764 * 100 + 1;     

 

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

 
std::array<int, BattleContext::kAbilityLevelSlotCount> random_distinct_slots(
        BattleContext& ctx, int owner, int target, int n) {
    std::array<int, BattleContext::kAbilityLevelSlotCount> picked{};
    const int total = BattleContext::kAbilityLevelSlotCount;
    const int count = (n < 0) ? 0 : ((n > total) ? total : n);
    bool used[BattleContext::kAbilityLevelSlotCount] = {false};
    for (int i = 0; i < count; ++i) {
        int slot = 0;
        for (int attempt = 0; attempt < 64; ++attempt) {
            slot = choose_soul_range(ctx, 748, 0, owner, target, 0, total - 1);
            if (!used[slot]) {
                break;
            }
        }
        used[slot] = true;
        picked[i] = slot;
    }
    return picked;
}

 
bool full_hp_at(const BattleContext* c, int owner, int slot) {
    if (!c || c->on_stage[owner] != slot) {
        return false;    
    }
    const ElfPet& pet = c->seerRobot[owner].elfPets[slot];
    return pet.hp > 0 && pet.hp >= pet.numericalBase[NumericalPropertyIndex::HP];
}

 
 
 

 
void arm_274_immune_counter(BattleContext* ctx, int owner) {
    if (!ctx || ctx->plugin_storage.count(k274Wire + owner)) {
        return;
    }
    ctx->plugin_storage.emplace(k274Wire + owner, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_IMMUNED, owner, ctx->roundCount,
         0,  false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c) {
                return;
            }
            if (ev.target != owner || ev.actor < 0 || ev.actor > 1
                || ev.actor == owner) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 274)) {
                return;
            }
            write_int(c, k274ImmCnt + owner, read_int(c, k274ImmCnt + owner) + 1);
        },
        WatcherScope::TEAM);
}

 
 
EffectResult k413_274_grant(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 274)) {
        return EffectResult::kOk;
    }
    arm_274_immune_counter(ctx, owner);
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, 274);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 274);
    const int pct = db_at(row, 2, -1);
    if (pct <= 0) {
        return EffectResult::kOk;    
    }
    const bool gated = pct >= 100;    
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  1,
                         k274ImmuneTicket,  true,
                        EffectScope::ON_STAGE,  0,
                         274, ImmunityTier::Modern,
                         nullptr, [owner, slot, pct, gated](BattleContext* c, int) {
                            if (gated && !full_hp_at(c, owner, slot)) {
                                return false;    
                            }
                             
                            c->plugin_storage[k274Audit + owner] = pct;
                             
                            return roll_soul_percent(*c, 274, 0, owner, owner, pct);
                        });
    return EffectResult::kOk;
}

 
 
 
 

 
 
 
 
EffectResult k413_748_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  1,
                         k748ImmuneTicket,  true,
                        EffectScope::ON_STAGE,  0,
                         748, ImmunityTier::Modern);
    return EffectResult::kOk;
}

 
 
EffectResult k413_748_steal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->stat_change || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 748)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 748);
    const int count = db_at(row, 1, 2);    
    if (count <= 0) {
        return EffectResult::kOk;
    }
    const std::array<int, BattleContext::kAbilityLevelSlotCount> slots =
        random_distinct_slots(*ctx, owner, opp, count);
    int landed = 0;
    for (int i = 0; i < count && i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int slot = slots[i];
         
        if (g_core->stat_drop(ctx, opp, slot,  1, owner)
            == StatDropResult::SUCCESS) {
            ++landed;
            (void)g_core->stat_change(ctx, owner, slot,  1);    
        }
    }
    if (landed > 0) {
        write_int(ctx, k748StealCnt + owner, read_int(ctx, k748StealCnt + owner) + landed);
    }
    return EffectResult::kOk;
}

 
 
 
 

 
 
EffectResult k413_764_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->plugin_storage.count(k764WireTake + owner)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(k764WireTake + owner, 1);
    const HostRow row = host_row(ctx, a, 764);
    const int seal_rounds = db_at(row, 0, 2);    
    if (seal_rounds <= 0) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, seal_rounds](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->seal_skill) {
                return;
            }
             
            if (ev.actor != owner || ev.target != 1 - owner || ev.amount <= 0
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 764)) {
                return;
            }
            if (c->getPet(ev.target).hp <= 0) {
                return;    
            }
             
            c->rule_center_.grant_seal(owner, -1, k764SealHandle, 1 - owner,
                SealKind::SEAL_ATTRIBUTE, 0, seal_rounds, true, EffectScope::ON_STAGE, nullptr,
                c->round_effect_valid_id[owner], false, c->roundCount);
            write_int(c, k764SealCnt + owner, read_int(c, k764SealCnt + owner) + 1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult k413_764_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !onstage_has_soul_mark(ctx, a.owner, 764)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, a, 764);
    const int amp = db_at(row, 1, 100);    
    const bool high = ctx->getPet(owner).hp > 0
        && ctx->getPet(owner).hp > ctx->getPet(opp).hp;    
    if (high && amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);
    }
    write_int(ctx, k764GateAmp + owner, high ? amp : 0);    
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(274, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k413_274_grant,
                               false,  false),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k413_274_grant,
                               false,  false)});

 
 
SOUL_PROGRAM(748, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k413_748_enter,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k413_748_steal,
                               false,  false, SoulScope::STAGE,
                               true)});

 
 
SOUL_PROGRAM(764, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k413_764_enter,
                               false,  true),
                    SOUL_NODE(State::BATTLE_ROUND_START, &k413_764_round_start,
                               false,  false)});
