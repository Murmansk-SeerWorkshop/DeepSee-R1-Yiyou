 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1899;
constexpr int kWiredKeyBase = 991439000;       
constexpr int kMustCritRoundBase = 991440000;  

bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
}

bool has_anomaly(BattleContext* ctx, int side, int id) {
    return g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, side, id);
}

 
bool has_any_anomaly(BattleContext* ctx, int side) {
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (has_anomaly(ctx, side, id)) {
            return true;
        }
    }
    return false;
}

 

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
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

 

EffectResult soulmark_1899_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int burn_pct = db_at(row, 0, -1);
    const int heal_pct = db_at(row, 1, -1);
    if (burn_pct < 0) {
        return EffectResult::kOk;    
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, burn_pct, heal_pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.amount <= 0) {
                return;    
            }
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            const int opp = 1 - owner;
            const int raw = wctx->ws.raw_attack_damage[owner];
            if (raw <= 0) {
                return;
            }
             
            if (heal_pct > 0 && has_anomaly(wctx, opp,
                                            static_cast<int>(AbnormalStatusId::Burn))
                && g_core && g_core->heal_amount) {
                (void)g_core->heal_amount(wctx, owner, raw * heal_pct / 100);
            }
            if (burn_pct > 0 && g_core && g_core->apply_anomaly_checked) {
                (void)g_core->apply_anomaly_checked(
                    wctx, opp, static_cast<int>(AbnormalStatusId::Burn),
                    random_anomaly_duration(), owner, burn_pct, ChanceSource::SoulMark);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_1899_fmr(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kMustCritRoundBase + owner);
    if (it == ctx->plugin_storage.end()
        || any_int_or(it->second, -1) != ctx->roundCount) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(it);
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 

EffectResult soulmark_1899_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    if (!has_any_anomaly(ctx, 1 - owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kMustCritRoundBase + owner] = ctx->roundCount + 1;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1899, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1899_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_1899_fmr,
                     false,  false, SoulScope::STAGE,
                     true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1899_round_end,
                     false,  false, SoulScope::STAGE,
                     true)});
