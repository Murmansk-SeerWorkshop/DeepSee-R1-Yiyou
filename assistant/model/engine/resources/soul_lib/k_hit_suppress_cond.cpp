 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>

namespace {

 
constexpr int kWiredBase   = 990168000;    
constexpr int k1314Hit     = 990168100;    
constexpr int k1314Miss    = 990168200;    
constexpr int k1314AtkUsed = 990168250;    
constexpr int k1576Snap    = 990168300;    
constexpr int k1843Hits    = 990168400;    
constexpr int k1843Gate    = 990168500;    
constexpr int k1843Attr    = 990168600;    
constexpr int k1576Pending = 990168700;    

int db_at(const std::vector<int>* db, int idx, int fallback) {
    if (db && idx >= 0 && idx < static_cast<int>(db->size())) {
        return (*db)[idx];
    }
    return fallback;
}

struct HostRow {
    const std::vector<int>* db = nullptr;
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

bool flag_set(const BattleContext* ctx, int base, int key) {
    const auto it = ctx->plugin_storage.find(
        static_cast<unsigned long long>(base + key));
    return it != ctx->plugin_storage.end() && std::any_cast<int>(it->second) != 0;
}

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const auto key = static_cast<unsigned long long>(kWiredBase + macro * 10 + owner);
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
bool executed_this_round(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->skill_use_seq[owner] > ctx->ws.skill_use_seq_round_start[owner];
}

bool executed_is_attack(const BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    return ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute);
}

 

 
EffectResult k6_1314_round_start(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1314)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 1314);
    const int pct = db_at(row.db, 0, 35);
    ctx->ws.hit_rate_mod_attack[1 - owner] = 1.0f - pct / 100.0f;
    return EffectResult::kOk;
}

 
 
 
EffectResult k6_1314_arm_event(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 1314, owner)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)
                || !onstage_has_soul_mark(wctx, owner, 1314)) {
                return;
            }
            wctx->plugin_storage[static_cast<unsigned long long>(
                k1314Hit + wctx->roundCount)] = 1;
        },
        WatcherScope::TEAM);
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, opp](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != opp || ev.used_attribute
                || !onstage_has_soul_mark(wctx, owner, 1314)) {
                return;
            }
            wctx->plugin_storage[static_cast<unsigned long long>(
                k1314AtkUsed + wctx->roundCount)] = 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k6_1314_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!g_core || !g_core->heal_amount || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1314)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, args, 1314);
    const int heal_denom = db_at(row.db, 1, 3);
    const int drop_count = db_at(row.db, 2, 3);
    if (flag_set(ctx, k1314Hit, ctx->roundCount)) {
        const int max_hp =
            ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]].numericalBase[
                NumericalPropertyIndex::HP];
        if (max_hp > 0) {
            (void)g_core->heal_amount(ctx, owner, max_hp / heal_denom);
        }
        return EffectResult::kOk;
    }
    if (flag_set(ctx, k1314AtkUsed, ctx->roundCount)) {    

        int picked[6] = {};
        int done = 0;
        int guard = 0;
        while (done < drop_count && guard < 100) {
            ++guard;
            const int slot = choose_soul_range(*ctx, 1314, 0, owner, opp, 0, 5);
            if (picked[slot]) {
                continue;
            }
            picked[slot] = 1;
            ++done;
            (void)g_core->stat_drop(ctx, opp, slot, 1, owner);
        }
    }
    return EffectResult::kOk;
}

 

 
EffectResult k6_1576_round_start(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1576)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, args, 1576);
    const int pct = db_at(row.db, 0, 50);
    bool any = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const int lvl = ctx->ability_levels[opp][i];
        any = any || lvl != 0;
        ctx->plugin_storage[static_cast<unsigned long long>(
            k1576Snap + ctx->roundCount * 6 + i)] = lvl;
    }
    if (any) {
        ctx->ws.hit_rate_mod_attack[opp] = 1.0f - pct / 100.0f;
    }
    return EffectResult::kOk;
}

 
EffectResult k6_1576_fmr_consume(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1576)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const auto pend = ctx->plugin_storage.find(
        static_cast<unsigned long long>(k1576Pending + opp));
    if (pend == ctx->plugin_storage.end()) {
        return EffectResult::kOk;
    }
    const int down = std::any_cast<int>(pend->second);
    ctx->plugin_storage.erase(pend);
    if (down > 0) {
        ctx->ws.preemptive_level[opp] -= down;
    }
    return EffectResult::kOk;
}

 
EffectResult k6_1576_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1576)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, args, 1576);
    const int fear_pct = db_at(row.db, 1, 50);
    bool changed = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        const auto it = ctx->plugin_storage.find(static_cast<unsigned long long>(
            k1576Snap + ctx->roundCount * 6 + i));
        const int snap = it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
        if (snap != ctx->ability_levels[opp][i]) {
            changed = true;
        }
    }
    bool landed = false;
    if (changed) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, static_cast<int>(AbnormalStatusId::Fear),
            random_anomaly_duration(), owner, fear_pct, ChanceSource::SoulMark);
        landed = anomaly_triggered(r);
    }
    if (landed) {
        return EffectResult::kOk;
    }
     
    const int slot = choose_soul_range(*ctx, 1576, 0, owner, opp, 0, 4);
    Skills& sk = ctx->seerRobot[opp].elfPets[ctx->on_stage[opp]].skills[slot];
    if (sk.pp >= 0) {
        (void)g_core->pp_zero_slot(ctx, opp, slot, owner);
    }
    ctx->plugin_storage[static_cast<unsigned long long>(k1576Pending + opp)] = 1;
    return EffectResult::kOk;
}

 

 
EffectResult k6_1843_round_start(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1843)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, args, 1843);
    const int base_pct = db_at(row.db, 1, 20);
    const int step = db_at(row.db, 2, 10);
    const int cap = db_at(row.db, 3, 60);
    const auto it = ctx->plugin_storage.find(static_cast<unsigned long long>(k1843Hits +
                                                                                    owner));
    const int hits = it == ctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
    const int pct = std::min(base_pct + step * hits, cap);
    ctx->ws.hit_rate_mod_attack[opp] = 1.0f - pct / 100.0f;
    if (ctx->getPet(owner).hp > ctx->getPet(opp).hp) {
        ctx->plugin_storage[static_cast<unsigned long long>(k1843Gate +
                                                            ctx->roundCount)] = 1;
    }
    return EffectResult::kOk;
}

 
 
EffectResult k6_1843_fmr_gate(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1843)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    if (ctx->getPet(owner).hp > ctx->getPet(opp).hp) {
        ctx->ws.preemptive_level[opp] -= 1;
    }
    return EffectResult::kOk;
}

 
 
EffectResult k6_1843_arm_event(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 18430, owner)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, opp](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != opp || !ev.used_attribute
                || !onstage_has_soul_mark(wctx, owner, 1843)
                || !flag_set(wctx, k1843Gate, wctx->roundCount)) {
                return;
            }
            wctx->plugin_storage[static_cast<unsigned long long>(
                k1843Attr + wctx->roundCount)] = 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult k6_1843_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1843)) {
        return EffectResult::kOk;
    }
    if (!flag_set(ctx, k1843Attr, ctx->roundCount)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    ctx->grant_skill_invalid(owner, opp, -1, 1843, SealKind::SEAL_ATTRIBUTE, 0, 1, false,
                             EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    return EffectResult::kOk;
}

 
EffectResult k6_1843_arm(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || watcher_wired(ctx, 1843, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)
                || !onstage_has_soul_mark(wctx, owner, 1843)) {
                return;
            }
            const auto key = static_cast<unsigned long long>(k1843Hits + owner);
            const auto it = wctx->plugin_storage.find(key);
            const int cur =
                it == wctx->plugin_storage.end() ? 0 : std::any_cast<int>(it->second);
            wctx->plugin_storage[key] = cur + 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
void k6_1843_exit(BattleContext* ctx, int owner) {
    if (!ctx) {
        return;
    }
    ctx->plugin_storage.erase(static_cast<unsigned long long>(k1843Hits + owner));
}

}   

 
 
 
 
SOUL_PROGRAM(1314, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,
                    &k6_1314_arm_event,  false,  true),
                   SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,
                    &k6_1314_round_start,  false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &k6_1314_round_start),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k6_1314_round_end)});
SOUL_PROGRAM(1576, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k6_1576_round_start,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &k6_1576_round_start),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &k6_1576_fmr_consume),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k6_1576_round_end)});
SOUL_PROGRAM(1843, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k6_1843_arm,
                     false,  true),
                   SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &k6_1843_arm_event,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &k6_1843_round_start),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &k6_1843_fmr_gate),
                   SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &k6_1843_round_end)});
SOUL_MARK_HOOKS(1843, nullptr, &k6_1843_exit);
