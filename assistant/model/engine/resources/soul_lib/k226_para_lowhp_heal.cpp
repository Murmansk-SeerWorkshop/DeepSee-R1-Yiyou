 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kMark = 869;
constexpr int kAuditChanceKeyBase = 990869000;    
constexpr int kWiredKeyBase = 990869100;          

 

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

 
bool own_attack_event(BattleContext* ctx, int owner, const BattleEvent& ev) {
    if (ev.actor != owner || ev.used_attribute) {
        return false;
    }
    return onstage_has_soul_mark(ctx, owner, kMark);
}

 
bool has_any_stat_boost(BattleContext* ctx, int side) {
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[side][i] > 0) {
            return true;
        }
    }
    return false;
}

 

EffectResult soulmark_869_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int base_pct = db_at(row, 0, -1);
    if (base_pct < 0) {
        return EffectResult::kOk;    
    }
    if (watcher_wired(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, base_pct](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || !own_attack_event(wctx, owner, ev)) {
                return;
            }
            const ElfPet& self = wctx->getPet(owner);
            const int max_hp = resolve_pet_max_hp(self);
            int pct = base_pct;
            if (max_hp > 0 && self.hp < max_hp) {
                 
                pct += (max_hp - self.hp) * 100 / max_hp;
            }
            wctx->plugin_storage[kAuditChanceKeyBase + owner] = pct;    
            if (g_core && g_core->apply_anomaly_checked) {
                (void)g_core->apply_anomaly_checked(
                    wctx, 1 - owner, static_cast<int>(AbnormalStatusId::Crippled),
                    random_anomaly_duration(), owner, pct, ChanceSource::SoulMark);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult soulmark_869_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMark)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, kMark);
    const int gate_denom = db_at(row, 1, 2);
    const int heal_denom = db_at(row, 2, 3);
    if (gate_denom <= 0 || heal_denom <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (self.hp <= 0 || max_hp <= 0) {
        return EffectResult::kOk;    
    }
    if (self.hp * gate_denom >= max_hp) {
        return EffectResult::kOk;    
    }
    if (!has_any_stat_boost(ctx, owner)) {
        return EffectResult::kOk;    
    }
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, max_hp / heal_denom);
    }
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(869, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_869_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_869_round_end,
                     false,  false)});
