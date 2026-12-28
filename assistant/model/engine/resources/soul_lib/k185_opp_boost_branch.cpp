 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1148BranchKey = 990185001;    

 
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
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.monster_id = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

bool is_attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

bool opponent_has_boost(const BattleContext* ctx, int opp) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            return true;
        }
    }
    return false;
}

int branch_flag(const BattleContext* ctx, int owner) {
    auto it = ctx->plugin_storage.find(k1148BranchKey + owner);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second, 0);
}

 
EffectResult soulmark_1148_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !g_core || !g_core->clear_stat_boosts) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
             
            if (!c || ev.target != 1 - owner || ev.actor != owner || ev.amount <= 0
                || !is_attack_damage_event(ev)) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, 1148)
                || branch_flag(c, owner) != 1) {
                return;    
            }
            (void)g_core->clear_stat_boosts(c, 1 - owner);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult soulmark_1148_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1148)) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const HostRow row = host_row(ctx, args, 1148);
    if (opponent_has_boost(ctx, opp)) {
        ctx->plugin_storage[k1148BranchKey + owner] = int{1};
        return EffectResult::kOk;    
    }
    ctx->plugin_storage[k1148BranchKey + owner] = int{0};
    const int amp = db_at(row, 0, 0);
    if (amp > 0) {
        ctx->ws.damage_add_pct[owner] += static_cast<float>(amp);    
    }
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(1148, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1148_arm),
                    SoulMarkNodeRef(State::BATTLE_ROUND_START,
                                    &soulmark_1148_round_start)});
