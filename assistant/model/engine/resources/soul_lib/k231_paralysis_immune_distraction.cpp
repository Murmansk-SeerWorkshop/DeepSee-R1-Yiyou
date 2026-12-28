 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1396;
constexpr int kWiredKeyBase = 991427000;       
constexpr int kLastRedBase = 991428000;        
constexpr int kFearChanceBase = 991429000;     
constexpr int kFearAuditBase = 991430000;      
constexpr int kDistractAuditBase = 991431000;  

 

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

bool watcher_wired(BattleContext* ctx, int owner) {
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 

EffectResult soulmark_1396_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int distract_pct = db_at(row, 0, -1);
    if (distract_pct < 0) {
        return EffectResult::kOk;    
    }
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         1u << static_cast<int>(AbnormalStatusId::Paralysis),
                         0,  kMark,
                         false, EffectScope::ON_STAGE,  0,
                         kMark, ImmunityTier::Modern);
     
    if (!watcher_wired(ctx, owner)) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,
             0,  false,
            [owner, distract_pct](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner || ev.amount <= 0) {
                    return;
                }
                if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                    return;    
                }
                if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                    return;
                }
                wctx->plugin_storage[kLastRedBase + owner] = ev.amount;    
                if (g_core && g_core->apply_anomaly_checked) {
                    wctx->plugin_storage[kDistractAuditBase + owner] = distract_pct;
                    (void)g_core->apply_anomaly_checked(
                        wctx, 1 - owner, static_cast<int>(AbnormalStatusId::Distraction),
                        random_anomaly_duration(), owner, distract_pct,
                        ChanceSource::SoulMark);
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 

EffectResult soulmark_1396_on_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int opp = 1 - owner;
    if (ctx->ws.skill_type_view[owner] != static_cast<int>(SkillType::Attribute)) {
         
        if (g_core && g_core->seal_skill) {
            (void)g_core->seal_skill(ctx,  owner,  opp,
                                      kMark,
                                      true,  false,
                                      db_at(row, 1, 1),
                                      0,  true,
                                      -1, EffectScope::ON_STAGE,
                                      false,  100,
                                      false);
        }
        return EffectResult::kOk;
    }
     
    int last_red = 0;
    const auto lit = ctx->plugin_storage.find(kLastRedBase + owner);
    if (lit != ctx->plugin_storage.end()) {
        last_red = any_int_or(lit->second, 0);
    }
    if (last_red > 0 && g_core && g_core->deal_pink_damage) {
        (void)g_core->deal_pink_damage(ctx, opp, last_red * db_at(row, 2, 50) / 100,
                                       DamageKind::PERCENT_VALUE, owner);
    }
     
    const int base_pct = db_at(row, 3, 50);
    const int step = db_at(row, 4, 20);
    int chance = base_pct;
    const auto cit = ctx->plugin_storage.find(kFearChanceBase + owner);
    if (cit != ctx->plugin_storage.end()) {
        chance = any_int_or(cit->second, base_pct);
    }
    ctx->plugin_storage[kFearAuditBase + owner] = chance;    
    bool landed = false;
    if (g_core && g_core->apply_anomaly_checked) {
        landed = anomaly_triggered(g_core->apply_anomaly_checked(
            ctx, opp, static_cast<int>(AbnormalStatusId::Fear),
            random_anomaly_duration(), owner, chance, ChanceSource::SoulMark));
    }
    ctx->plugin_storage[kFearChanceBase + owner] =
        landed ? base_pct : std::min(100, chance + step);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(1396, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1396_enter,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_FIRST_ON_SKILL_HIT, &soulmark_1396_on_hit,
                     false,  false),
                   SoulMarkNodeRef(State::BATTLE_SECOND_ON_SKILL_HIT, &soulmark_1396_on_hit,
                     false,  false)});
