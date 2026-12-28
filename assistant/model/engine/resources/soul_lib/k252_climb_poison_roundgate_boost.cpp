 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <entities/skills.h>

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 1177;
constexpr int kWiredKeyBase = 991452000;       
constexpr int kPoisonChanceBase = 991453000;   
constexpr int kPoisonAuditBase = 991454000;    

bool anomaly_landed(ApplyAnomalyResult r) {
    return r == ApplyAnomalyResult::SUCCESS
        || r == ApplyAnomalyResult::DURATION_EXTENDED
        || r == ApplyAnomalyResult::REPLACED_EXISTING
        || r == ApplyAnomalyResult::CONVERTED;
}

bool has_any_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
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

 

EffectResult soulmark_1177_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int base_pct = db_at(row, 0, -1);
    const int step = db_at(row, 1, -1);
    const int cap = db_at(row, 2, -1);
    const int round_gate_pct = db_at(row, 3, -1);
    if (base_pct < 0 || step <= 0 || cap <= 0 || round_gate_pct <= 0) {
        return EffectResult::kOk;    
    }
    const int key = kWiredKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);

     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, round_gate_pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, kMark)) {
                return;
            }
             
             
            if (!c->has_round_effects(bucket_owner)
                && !c->rule_center_.has_round_type(bucket_owner)) {
                return;
            }
            d.reduce_general(round_gate_pct);
        });

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base_pct, step, cap](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner || ev.used_attribute) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, kMark)) {
                return;
            }
            int cur = base_pct;
            const auto it = wctx->plugin_storage.find(kPoisonChanceBase + owner);
            if (it != wctx->plugin_storage.end()) {
                cur = any_int_or(it->second, base_pct);
            }
            wctx->plugin_storage[kPoisonAuditBase + owner] = cur;     
            if (g_core && g_core->apply_anomaly_checked) {
                (void)g_core->apply_anomaly_checked(
                    wctx, 1 - owner, static_cast<int>(AbnormalStatusId::Poison),
                    random_anomaly_duration(), owner, cur, ChanceSource::SoulMark);
            }
            wctx->plugin_storage[kPoisonChanceBase + owner] =
                cur >= cap ? cap : std::min(cap, cur + step);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_1177_skill_effect(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5 || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (!has_any_boost(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int boost_pct = db_at(row, 4, -1);
    if (boost_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += boost_pct;
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1177, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1177_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT,
                    &soulmark_1177_skill_effect,  false,  false),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT,
                    &soulmark_1177_skill_effect,  false,  false)});
