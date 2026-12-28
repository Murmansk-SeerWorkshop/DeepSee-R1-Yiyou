#include <algorithm>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <primitives/battle_primitives.h>

 
EffectResult soulmark_1057_leap_route(BattleContext* ctx, const EffectArgs& args);

namespace {

constexpr int kWiredKeyBase = 990681000;    

bool watcher_wired(BattleContext* ctx, int macro, int owner) {
    const int key = kWiredKeyBase + macro * 10 + owner;
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

bool is_attack_damage_event(const BattleEvent& ev) {
    return ev.state == static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
        || ev.state == static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE);
}

 
void reflect_fixed(BattleContext* ctx, int owner, int foe, int amount) {
    if (amount <= 0 || !g_core || !g_core->deal_pink_damage) {
        return;
    }
    const ElfPet& foe_pet = ctx->getPet(foe);
    if (foe_pet.hp <= 0) {
        return;
    }
    g_core->deal_pink_damage(ctx, foe, amount, DamageKind::FIXED, owner);
}

 

EffectResult soulmark_11_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, 11);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const std::vector<int>& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    int denom = -1;
    if (!db.empty() && db[0] > 0) {
        denom = db[0];    
    } else {
        const int monster = ctx->seerRobot[owner].elfPets[slot].soulMark.monster_id;
        if (monster == 2580) {
            denom = 6;
        } else if (monster == 1203 || monster == 1204) {
            denom = 8;
        }
    }
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, 11, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, denom](BattleContext* wctx, const BattleEvent& ev) {
             
             
             
            if (!wctx || ev.target != owner || ev.actor < 0 || ev.actor > 1
                || ev.actor == owner || ev.amount <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, 11) || !is_attack_damage_event(ev)) {
                return;
            }
            reflect_fixed(wctx, owner, ev.actor, ev.amount / denom);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 

EffectResult flat_reflect_arm_impl(BattleContext* ctx, const EffectArgs& args, int macro,
                                   int fallback_amount, bool attack_only) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, macro);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const std::vector<int>& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int amount = (!db.empty() && db[0] > 0) ? db[0] : fallback_amount;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, macro, owner)) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner, amount, macro, attack_only](BattleContext* wctx, const BattleEvent& ev) {
             
            if (!wctx || ev.target != owner || ev.actor < 0 || ev.actor > 1
                || ev.actor == owner || ev.amount <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(wctx, owner, macro)) {
                return;
            }
             
             
            if (attack_only && !is_attack_damage_event(ev)) {
                return;
            }
            reflect_fixed(wctx, owner, ev.actor, amount);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult soulmark_328_arm(BattleContext* ctx, const EffectArgs& args) {
    return flat_reflect_arm_impl(ctx, args, 328, 60,  false);
}

EffectResult soulmark_1057_arm(BattleContext* ctx, const EffectArgs& args) {
    return flat_reflect_arm_impl(ctx, args, 1057, 250,  true);    
}

 

EffectResult soulmark_386_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, 386);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
    const std::vector<int>& db = ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    const int anomaly_window = (!db.empty() && db[0] > 0) ? db[0] : 0;
    const bool guard_on_double_def = (db.size() >= 2) ? db[1] == 1 : true;

     
    if (guard_on_double_def && !watcher_wired(ctx, 386, owner)) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner || ev.actor == owner || ev.amount <= 0) {
                    return;
                }
                if (!onstage_has_soul_mark(wctx, owner, 386) || !is_attack_damage_event(ev)) {
                    return;
                }
                if (g_core && g_core->stat_change) {
                    g_core->stat_change(wctx, owner,  2, 1);
                    g_core->stat_change(wctx, owner,  3, 1);
                }
            },
            WatcherScope::TEAM);
    }

     
    if (anomaly_window <= 0) {
        return EffectResult::kOk;    
    }
    constexpr int kFirstEntranceUsedKey = 990682000 + 386 * 10;    
    const int used_key = kFirstEntranceUsedKey + owner;
    if (ctx->plugin_storage.count(used_key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(used_key, 1);
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         anomaly_window,  386 * 10 + 1,
                         false, EffectScope::ON_STAGE,  0,
                         386,  ImmunityTier::Modern);
    ctx->rule_center_.grant_reflect(owner,  -1,  386,
                                     owner,  anomaly_window);
    return EffectResult::kOk;
}

 

constexpr int kInheritBoostsKeyBase = 990683000;    

bool host_died(BattleContext* ctx, int side, int slot, int mark_id) {
    if (slot < 0 || slot > 5) {
        return false;
    }
    return ctx->seerRobot[side].elfPets[slot].soulMark.id == mark_id;
}

EffectResult soulmark_330_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (watcher_wired(ctx, 330, owner)) {
        return EffectResult::kOk;
    }
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || !host_died(wctx, owner, ev.slot, 330)) {
                return;
            }
             
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                const int level = wctx->ability_levels[owner][i];
                wctx->plugin_storage[kInheritBoostsKeyBase + owner * 10 + i] = std::max(0, level);
            }
             
             
            if (g_core && g_core->apply_anomaly_checked) {
                for (int id = 0; id <= static_cast<int>(AbnormalStatusId::SlowFreeze); ++id) {
                    if (wctx->roundCount < wctx->abnormal_status_end_round[owner][id]) {
                        g_core->apply_anomaly_checked(wctx, 1 - owner, id,
                                                      random_anomaly_duration(), owner,
                                                       -1, ChanceSource::SoulMark);
                    }
                }
            }
        },
        WatcherScope::TEAM);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.actor != owner) {
                return;
            }
            const auto snapshot = wctx->plugin_storage.find(kInheritBoostsKeyBase + owner * 10);
            if (snapshot == wctx->plugin_storage.end()) {
                return;    
            }
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                const int level = any_int_or(
                    wctx->plugin_storage[kInheritBoostsKeyBase + owner * 10 + i]);
                if (level > 0) {
                    wctx->ability_levels[owner][i] = std::min(level, 6);    
                }
            }
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                wctx->plugin_storage.erase(kInheritBoostsKeyBase + owner * 10 + i);    
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(11, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_11_arm,
                    false,  true)});
SOUL_PROGRAM(328, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_328_arm,
                     false,  true)});
SOUL_PROGRAM(330, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_330_arm,
                     false,  true)});
SOUL_PROGRAM(386, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_386_arm,
                     false,  true)});
SOUL_PROGRAM(1057, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1057_arm,
                      false,  true),
                    SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_1057_leap_route,
                      false,  false)});
