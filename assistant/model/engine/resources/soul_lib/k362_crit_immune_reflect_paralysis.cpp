 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 786;
constexpr int kEpochKey = 786 * 100 + 9;         
constexpr int kPrioPendingKey = 786 * 100 + 1;   
constexpr int kWatcherWiredBase = 990786000;     
constexpr int kParalysisFallback = 19;           
constexpr int kParalysisRounds = 2;              

 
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

 
EffectResult k362_786_arm_block(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(kEpochKey);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(kEpochKey, int{-1}).first;
    }
    if (int* epoch = std::any_cast<int>(&it->second)) {
        if (*epoch == ctx->pipeline_valid_id[owner]) {
            return EffectResult::kOk;
        }
        *epoch = ctx->pipeline_valid_id[owner];
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int heal = db_at(row, 0, 500);
    const int prio = db_at(row, 1, 2);
    if (heal <= 0) {
        return EffectResult::kOk;    
    }
    ctx->register_damage_effect(
        DamagePhase::BLOCK, owner, DamageEffectCategory::BLOCK,
        [owner, heal, prio](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
             
            if (d.defenderId != bucket_owner || !d.isRed || !d.isCrit || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMarkId)) {
                return;
            }
            const int reflected = d.final;    
            d.base = 0;
            d.afterAdd = 0;
            d.afterMul = 0;
            d.final = 0;
            d.addPct = 0;
            d.mulCoef = 0.0;
             
            if (d.attackerId >= 0 && d.attackerId <= 1 && g_core
                && g_core->deal_pink_damage) {
                if (reflected > 0) {
                    g_core->deal_pink_damage(c, d.attackerId, reflected, DamageKind::FIXED,
                                             bucket_owner);
                }
            }
             
            if (g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(c, bucket_owner, heal);
            }
             
            if (prio > 0) {
                ElfPet& host = c->getPet(bucket_owner);
                auto pit = host.soulmark_storage.find(kPrioPendingKey);
                if (pit == host.soulmark_storage.end()) {
                    host.soulmark_storage.emplace(kPrioPendingKey, int{1});
                } else {
                    if (int* v = std::any_cast<int>(&pit->second)) {
                        *v = 1;
                    }
                }
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k362_786_arm_watcher(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int wired_key = kWatcherWiredBase + owner;
    if (ctx->plugin_storage.count(wired_key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(wired_key, 1);
    const HostRow row = host_row(ctx, a, kMarkId);
    const int pct = db_at(row, 2, 50);
    const int anomaly_id = db_at(row, 3, kParalysisFallback);
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, owner, ctx->roundCount,
         0,  false,
        [owner, pct, anomaly_id](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner) {
                return;    
            }
            if (ev.stat_loss_kind != 0) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, kMarkId)) {
                return;
            }
            const int foe = wctx->opponent(owner);
            bool landed = false;
            if (g_core && g_core->apply_anomaly_checked && pct > 0 && anomaly_id > 0) {
                 
                const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                    wctx, foe, anomaly_id, kParalysisRounds, owner, pct,
                    ChanceSource::SoulMark);
                landed = anomaly_triggered(r);
            }
            if (!landed && g_core && g_core->break_round_effects) {
                 
                (void)g_core->break_round_effects(wctx, foe);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k362_786_move_right(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_pet_with_soulmark(owner, kMarkId);
    if (host_slot < 0 || host_slot > 5) {
        return EffectResult::kOk;
    }
    auto& st = ctx->seerRobot[owner].elfPets[host_slot].soulmark_storage;
    auto it = st.find(kPrioPendingKey);
    if (it == st.end()) {
        return EffectResult::kOk;
    }
    int* pending = std::any_cast<int>(&it->second);
    if (!pending || *pending != 1) {
        return EffectResult::kOk;
    }
    *pending = 0;    
    const HostRow row = host_row(ctx, a, kMarkId);
    const int prio = db_at(row, 1, 2);
    if (prio > 0) {
        ctx->ws.preemptive_level[owner] += prio;    
    }
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(kMarkId, {
    SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k362_786_arm_block,
               false,  true, SoulScope::STAGE,  true),
    SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k362_786_arm_watcher,
               false,  true, SoulScope::STAGE,  true),
    SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k362_786_move_right,
               false,  false, SoulScope::STAGE,  true),
});
