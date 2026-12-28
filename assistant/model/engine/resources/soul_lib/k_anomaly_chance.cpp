 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kAuditChanceKeyBase = 990670000;    
constexpr int kWiredKeyBase = 990671000;          

 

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

 
int row_value(const HostRow& row, int db_idx,
              std::initializer_list<std::pair<int, int>> monster_table) {
    const int from_db = db_at(row, db_idx, -1);
    if (from_db >= 0) {
        return from_db;
    }
    for (const auto& [monster, value] : monster_table) {
        if (row.monster_id == monster) {
            return value;
        }
    }
    return -1;
}

 
bool anomaly_unmodeled(int anomaly_id) {
    return anomaly_id == static_cast<int>(AbnormalStatusId::Bleed)
        || anomaly_id == static_cast<int>(AbnormalStatusId::Blind);
}

 
void apply_chance_anomaly(BattleContext* ctx, int actor, int target, int anomaly_id,
                          int duration_rounds, int pct, bool ancient) {
    if (!ctx || !g_core || pct <= 0 || anomaly_unmodeled(anomaly_id)
        || !is_valid_abnormal_status_id(anomaly_id)) {
        return;
    }
    if (ancient && g_core->apply_anomaly_ancient_checked) {
        g_core->apply_anomaly_ancient_checked(ctx, target, anomaly_id, duration_rounds, actor,
                                              pct, ChanceSource::SoulMark);
    } else if (!ancient && g_core->apply_anomaly_checked) {
        g_core->apply_anomaly_checked(ctx, target, anomaly_id, duration_rounds, actor, pct,
                                      ChanceSource::SoulMark);
    }
}

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
bool self_attack_skill_event(BattleContext* ctx, int owner, const BattleEvent& ev, int mark_id) {
    if (ev.actor != owner || ev.used_attribute) {
        return false;
    }
    return onstage_has_soul_mark(ctx, owner, mark_id);
}

 

EffectResult soulmark_114_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 114);
    const int pct = db_at(row, 0, -1);
    const int anomaly = db_at(row, 1, -1);
    if (pct <= 0 || anomaly < 0 || anomaly_unmodeled(anomaly)) {
        return EffectResult::kOk;    
    }
    if (watcher_wired(ctx, 114, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct, anomaly](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || !onstage_has_soul_mark(wctx, owner, 114)) {
                return;
            }
             
            apply_chance_anomaly(wctx, owner, 1 - owner, anomaly, random_anomaly_duration(),
                                 pct,  true);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_262_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 262);
    const int pct = row_value(row, 0, {{2439, 20}, {2440, 20}});
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, 262, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.actor == owner) {
                return;    
            }
            if (!onstage_has_soul_mark(wctx, owner, 262)) {
                return;
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            apply_chance_anomaly(wctx, owner, ev.actor, static_cast<int>(AbnormalStatusId::Poison),
                                 random_anomaly_duration(), pct,  false);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_265_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 265);
     
    int pct = db_at(row, 1, -1);
    int anomaly = db_at(row, 2, -1);
    int window_rounds = 0;    
    if (pct < 0) {
        pct = row_value(row, 0, {{2458, 30}, {2459, 30}});
        anomaly = static_cast<int>(AbnormalStatusId::Frostbite);
        window_rounds = 2;
    }
    if (pct <= 0 || anomaly < 0 || anomaly_unmodeled(anomaly)) {
        return EffectResult::kOk;    
    }
    if (watcher_wired(ctx, 265, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct, anomaly, window_rounds](BattleContext* wctx, const BattleEvent& ev) {
            if (!self_attack_skill_event(wctx, owner, ev, 265)) {
                return;
            }
            if (window_rounds > 0 && wctx->roundCount + 1 > window_rounds) {
                return;    
                           
            }
            apply_chance_anomaly(wctx, owner, 1 - owner, anomaly, random_anomaly_duration(),
                                 pct,  false);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_306_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 306)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 306);
    const int pct = db_at(row, 0, 15);
    const int anomaly = db_at(row, 1, static_cast<int>(AbnormalStatusId::Fear));
    apply_chance_anomaly(ctx, owner, 1 - owner, anomaly, random_anomaly_duration(), pct,
                          false);
    return EffectResult::kOk;
}

 

EffectResult soulmark_358_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 358);
    const int pct = db_at(row, 2, -1);
    const int anomaly = db_at(row, 3, -1);
    if (pct <= 0 || anomaly < 0 || anomaly_unmodeled(anomaly)) {
        return EffectResult::kOk;    
    }
    if (watcher_wired(ctx, 358, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, pct, anomaly](BattleContext* wctx, const BattleEvent& ev) {
            if (!self_attack_skill_event(wctx, owner, ev, 358)) {
                return;
            }
             
            apply_chance_anomaly(wctx, owner, 1 - owner, anomaly,  2, pct,
                                  false);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_662_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 662);
    const int base_pct = db_at(row, 1, -1);
    const int anomaly = db_at(row, 2, -1);
    const int step_threshold = db_at(row, 3, 50);
    const int step_pct = db_at(row, 4, 5);
    const int cap_pct = db_at(row, 5, 50);
    if (base_pct < 0 || anomaly < 0 || anomaly_unmodeled(anomaly) || step_threshold <= 0
        || step_pct <= 0 || cap_pct <= 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, 662, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base_pct, anomaly, step_threshold, step_pct, cap_pct](BattleContext* wctx,
                                                                      const BattleEvent& ev) {
            if (!self_attack_skill_event(wctx, owner, ev, 662)) {
                return;
            }
            const ElfPet& self = wctx->getPet(owner);
            const int max_hp = resolve_pet_max_hp(self);
            const int lost = std::max(0, max_hp - self.hp);
             
            const int pct = std::min(base_pct + lost / step_threshold * step_pct, cap_pct);
            wctx->plugin_storage[kAuditChanceKeyBase + owner] = pct;    
            apply_chance_anomaly(wctx, owner, 1 - owner, anomaly, random_anomaly_duration(),
                                 pct,  false);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
 
 
SOUL_PROGRAM(114, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_114_arm,
                     false,  true)});
SOUL_PROGRAM(262, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_262_arm,
                     false,  true)});
SOUL_PROGRAM(265, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_265_arm,
                     false,  true)});
SOUL_PROGRAM(306, {SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_306_round_start)});
SOUL_PROGRAM(358, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_358_arm,
                     false,  true)});
SOUL_PROGRAM(662, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_662_arm,
                     false,  true)});
