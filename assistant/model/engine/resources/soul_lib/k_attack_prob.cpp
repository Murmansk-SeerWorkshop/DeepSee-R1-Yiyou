 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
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

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = 990164000 + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

 
bool own_attack_event(BattleContext* ctx, int owner, const BattleEvent& ev, int mark_id) {
    if (ev.actor != owner || ev.used_attribute) {
        return false;
    }
    return onstage_has_soul_mark(ctx, owner, mark_id);
}

 
 
enum class AttackRider {
    FixedDamage,    
    Burn,           
    Kill            
};

template <AttackRider RIDER>
void rider_dispatch(BattleContext* c, int mark_id, int owner, int opp, int pct_raw, int arg2) {
    if (RIDER == AttackRider::Kill) {
         
        const int pct = pct_raw / 10;
        if (!roll_soul_percent(*c, mark_id, 0, owner, opp, pct)) {
            return;
        }
        if (c->getPet(opp).hp <= 0) {
            return;    
        }
        if (g_core && g_core->force_hp_to_zero) {
            (void)g_core->force_hp_to_zero(c, opp, owner);
        }
        return;
    }
    if (RIDER == AttackRider::FixedDamage) {
        if (!roll_soul_percent(*c, mark_id, 0, owner, opp, pct_raw)) {
            return;
        }
        if (g_core && g_core->fixed_damage) {
            (void)g_core->fixed_damage(c, opp, arg2);
        }
        return;
    }
     
    if (g_core && g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(c, opp, arg2, random_anomaly_duration(),
                                            owner, pct_raw, ChanceSource::SoulMark);
    }
}

template <AttackRider RIDER>
EffectResult attack_prob_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    constexpr int MARK = (RIDER == AttackRider::FixedDamage) ? 109
        : ((RIDER == AttackRider::Burn) ? 116 : 151);
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, MARK, owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, MARK);
    const int db0 = db_at(row, 0, -1);
    const int db1 = db_at(row, 1, -1);
    if (db0 <= 0) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner, db0, db1](BattleContext* c, const BattleEvent& ev) {
            if (!c || !own_attack_event(c, owner, ev, MARK)) {
                return;
            }
            rider_dispatch<RIDER>(c, MARK, owner, 1 - owner, db0, db1);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult soulmark_109_arm(BattleContext* ctx, const EffectArgs& args) {
    return attack_prob_arm<AttackRider::FixedDamage>(ctx, args);
}
EffectResult soulmark_116_arm(BattleContext* ctx, const EffectArgs& args) {
    return attack_prob_arm<AttackRider::Burn>(ctx, args);
}
EffectResult soulmark_151_arm(BattleContext* ctx, const EffectArgs& args) {
    return attack_prob_arm<AttackRider::Kill>(ctx, args);
}

 

 
int row_pct_266(const HostRow& row, int db0) {
    if (db0 > 0) {
        return db0;
    }
    for (const auto& [monster, value] :
         {std::pair<int, int>{2462, 5}, {2563, 8}, {2761, 8}}) {
        if (row.monster_id == monster) {
            return value;
        }
    }
    return -1;
}

EffectResult soulmark_266_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!onstage_has_soul_mark(ctx, owner, 266)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 266);
    const int db0 = db_at(row, 0, -1);
    const int pct = row_pct_266(row, db0);
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod_attack[1 - owner] = 1.0f - static_cast<float>(pct) / 100.0f;
    return EffectResult::kOk;
}

EffectResult soulmark_266_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, 266, owner)) {
        return EffectResult::kOk;
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(109, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_109_arm,
                     false,  true)});
SOUL_PROGRAM(116, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_116_arm,
                     false,  true)});
SOUL_PROGRAM(151, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_151_arm,
                     false,  true)});
SOUL_PROGRAM(266, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_266_arm,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_266_round_start,
                     false,  false)});
