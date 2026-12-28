 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "common.h"
#include <primitives/ade_fa7053b3_skill_heal.h>

#include "../tianqi_dijun_runtime.h"
#include "../ade_b37e2c67_light.h"

namespace {

constexpr int kDijunMarkId = 1128;

 
constexpr int kHandleYuPink = 11281;     
constexpr int kHandleYuAnomaly = 11282;  
constexpr int kHandleZhenBreak = 11283;  
constexpr int kHandleZhenHealBlock = 11284;  

 
inline bool used_skill_this_round_local(BattleContext* ctx, int owner) {
    constexpr int kActionSelectSkill = 1;    
    return ctx && owner >= 0 && owner <= 1
        && ctx->roundChoice[owner][0] == kActionSelectSkill;
}

 
 
inline int alive_count(const BattleContext* ctx, int side) {
    int n = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (!ctx->is_vanished(side, slot) && ctx->seerRobot[side].elfPets[slot].hp > 0) {
            ++n;
        }
    }
    n += ctx->count_extra_spirits(side, ExtraSpiritState::ALIVE);
    return n;
}

inline bool dijun_host_alive(const BattleContext* ctx, int owner, int host_slot) {
    if (!ctx || owner < 0 || owner > 1 || host_slot < 0 || host_slot >= 6) {
        return false;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    return !ctx->is_vanished(owner, host_slot) && host.hp > 0;
}

 
 
 
inline bool in_side_action_window(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    const State st = ctx->currentState;
    const bool first_phase = st >= State::BATTLE_FIRST_ACTION_START
        && st <= State::BATTLE_FIRST_ACTION_END;
    const bool second_phase = st >= State::BATTLE_SECOND_ACTION_START
        && st <= State::BATTLE_SECOND_ACTION_END;
    if (!first_phase && !second_phase) {
        return false;
    }
    if (ctx->ws.preemptive_right == PreemptiveRight::NONE) {
        return false;
    }
    if (first_phase) {
        return !ctx->is_second_mover(side);
    }
    return ctx->is_second_mover(side);
}

 
void dijun_punish_bless(BattleContext* ctx, int owner, int host_slot) {
    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    TianqiDijunRuntime& rt = dijun_rt(host.soulmark_storage);
    const bool no_decay = rt.next_entry_no_decay;
    rt.next_entry_no_decay = false;    
    const int denom = (rt.entry_count <= 1 || no_decay) ? 3 : 9;

     
    const int opp = 1 - owner;
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[opp]) {
            continue;    
        }
        ElfPet& pet = ctx->seerRobot[opp].elfPets[slot];
        if (pet.hp <= 0 || ctx->is_vanished(opp, slot)) {
            continue;
        }
        if (ctx->off_field_stats_protected(opp, slot)) {
            continue;    
        }
        const int dmg = resolve_pet_max_hp(pet) / denom;
        if (dmg <= 0) {
            continue;
        }
        pet.hp = std::max(1, pet.hp - dmg);    
    }

     
     
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[owner]) {
            continue;
        }
        ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
        if (pet.hp <= 0 || ctx->is_vanished(owner, slot)) {
            continue;
        }
        const int amount = resolve_pet_max_hp(pet) / denom;
        if (amount <= 0) {
            continue;
        }
        pet.hp = std::min(resolve_pet_max_hp(pet), pet.hp + amount);
    }
}

 
 
 
EffectResult soulmark_1128_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_mark_in_roster(owner, kDijunMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;    
    }
    ElfPet& host = ctx->seerRobot[owner].elfPets[host_slot];
    TianqiDijunRuntime& rt = dijun_rt(host.soulmark_storage);

     
     
     
    auto dijun_self_active = [owner, host_slot](const BattleContext* c, int) {
        return c && c->on_stage[owner] == host_slot && dijun_host_alive(c, owner, host_slot);
    };
    ctx->grant_immunity(owner, ImmunityType::PINK_DAMAGE, coverage_all(),
                         0,  0, kHandleYuPink,
                         true, EffectScope::TEAM,  0,
                         kDijunMarkId, ImmunityTier::Ancient,
                        dijun_self_active);
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  0, kHandleYuAnomaly,
                         true, EffectScope::TEAM,  0,
                         kDijunMarkId, ImmunityTier::Ancient,
                        dijun_self_active);

     
    const int opp = 1 - owner;
    ctx->grant_immunity(owner, ImmunityType::BREAK, coverage_all(), 0, 0,
                        kHandleZhenBreak,  true, EffectScope::TEAM, 0,
                        kDijunMarkId, ImmunityTier::Modern,
                        [owner, host_slot](const BattleContext* c, int) {
                            return c && dijun_host_alive(c, owner, host_slot)
                                && alive_count(c, owner) == 1;
                        });
    ctx->grant_immunity(opp, ImmunityType::HEAL_BLOCK, coverage_all(), 0, 0,
                        kHandleZhenHealBlock,  false, EffectScope::TEAM, 0,
                        kDijunMarkId, ImmunityTier::Modern,
                        [owner, host_slot, opp](const BattleContext* c, int) {
                             
                            return c && c->on_stage[owner] == host_slot
                                && dijun_host_alive(c, owner, host_slot)
                                && alive_count(c, opp) == 1
                                && in_side_action_window(c, opp);
                        });

    if (!rt.watchers_registered) {
        rt.watchers_registered = true;

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.actor != owner) {
                    return;
                }
                const int enter_slot = wctx->on_stage[owner];
                ElfPet& entrant = wctx->seerRobot[owner].elfPets[enter_slot];
                 
                dijun_stamp_entry(entrant.on_stage_storage, entry_window::first(wctx, ev),
                                  entrant.hp > 0 && entrant.hp == resolve_pet_max_hp(entrant));
                 
                if (enter_slot != host_slot || wctx->is_vanished(owner, host_slot)) {
                    return;
                }
                ElfPet& host = wctx->seerRobot[owner].elfPets[host_slot];
                TianqiDijunRuntime& rt = dijun_rt(host.soulmark_storage);
                ++rt.entry_count;
                dijun_punish_bless(wctx, owner, host_slot);
            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx) {
                    return;
                }
                 
                if (ev.target == owner && ev.slot == host_slot
                    && roll_soul_percent(*wctx, kDijunMarkId, 0, owner, 1 - owner, 30)) {
                    const int opp = 1 - owner;
                    std::vector<ChanceOption> candidates;
                    for (int slot = 0; slot < 6; ++slot) {
                        if (slot == wctx->on_stage[opp]) {
                            continue;    
                        }
                        const ElfPet& pet = wctx->seerRobot[opp].elfPets[slot];
                        if (pet.hp <= 0 || wctx->is_vanished(opp, slot)) {
                            continue;
                        }
                        candidates.push_back({slot, 1});    
                    }
                     
                    for (int i = 0; i < static_cast<int>(wctx->extra_spirits[opp].size()); ++i) {
                        if (wctx->extra_spirits[opp][i].state == ExtraSpiritState::ALIVE) {
                            candidates.push_back({6 + i, 1});
                        }
                    }
                    if (!candidates.empty()) {
                        const int picked = choose_soul_slot(*wctx, kDijunMarkId, 1, owner, opp, candidates);
                        if (picked >= 6 && picked - 6 < static_cast<int>(wctx->extra_spirits[opp].size())) {
                            wctx->extra_spirits[opp][picked - 6].state = ExtraSpiritState::DEAD;
                        } else if (picked >= 0 && picked < 6) {
                            ElfPet& victim = wctx->seerRobot[opp].elfPets[picked];
                            victim.hp = 0;
                             
                            if (victim.soulMark.id == 922) {
                                victim.soulmark_storage[light04::revived] = 1;
                            }
                            g_core->defeat_pet(wctx, opp, picked, owner, DefeatCause::EFFECT);
                        }
                    }
                }
                 
                 
            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_VANISH, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.target != owner || ev.slot != host_slot) {
                    return;
                }
                wctx->revoke_immunity(owner, kHandleYuPink);
                wctx->revoke_immunity(owner, kHandleYuAnomaly);
                wctx->revoke_immunity(owner, kHandleZhenBreak);
                wctx->revoke_immunity(1 - owner, kHandleZhenHealBlock);
            },
            WatcherScope::TEAM);
    }

     
     
    if (!rt.battle_start_done && ctx->on_stage[owner] == host_slot) {
        rt.battle_start_done = true;
        rt.entry_count = 1;
        dijun_punish_bless(ctx, owner, host_slot);
    }
    if (!rt.deploy_stamped && ctx->currentState == State::OPERATION_ENTER_EXIT_STAGE) {
        rt.deploy_stamped = true;
        ElfPet& deploy = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
        dijun_stamp_entry(deploy.on_stage_storage, 0,
                          deploy.hp > 0 && deploy.hp == resolve_pet_max_hp(deploy));
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_1128_aid_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    if (ctx->find_pet_with_soulmark(owner, kDijunMarkId) < 0) {
        return EffectResult::kOk;
    }
    const ElfPet& onstage = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    const DijunAidStamp* stamp = dijun_stamp_find(onstage.on_stage_storage);
    if (!stamp || stamp->round != ctx->roundCount || !stamp->full_hp) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += 1;    
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_1128_array_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !g_core || !g_core->count_dead) {
        return EffectResult::kOk;
    }
    const int dead = g_core->count_dead(ctx, owner, DeadScope::ALL);
    if (dead <= 0) {
        return EffectResult::kOk;
    }
     
    for (int i = 0; i < 4; ++i) {
        if (ctx->ws.damage_reduce_add[owner][i] == 0) {
            ctx->ws.damage_reduce_add[owner][i] = 10 * dead;
            break;
        }
    }
     
    ctx->ws.damage_add_pct[owner] += static_cast<float>(10 * dead);
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_1128_array_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !used_skill_this_round_local(ctx, owner)) {
        return EffectResult::kOk;
    }
    ElfPet& host = ctx->getPet(owner);
    if (host.soulMark.id != kDijunMarkId || host.hp <= 0) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    int off_field_alive = 0;
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[opp]) {
            continue;
        }
        const ElfPet& pet = ctx->seerRobot[opp].elfPets[slot];
        if (pet.hp > 0 && !ctx->is_vanished(opp, slot)) {
            ++off_field_alive;
        }
    }
    off_field_alive += ctx->count_extra_spirits(opp, ExtraSpiritState::ALIVE);
    if (off_field_alive <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(host);
    const int amount = max_hp * off_field_alive / 10;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int before = host.hp;
    const bool skill_blocked = ctx->rule_center_.has_carrier(owner, 679, ctx->roundCount);
    if (g_core && g_core->heal_amount) {
        skill_heal::Scope source(ctx, owner);
        g_core->heal_amount(ctx, owner, amount);
    }
    const int healed = skill_blocked ? std::min(amount, max_hp - before) : host.hp - before;
    if (healed > 0 && g_core && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, opp, healed, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 

}   

 
 
 
 
 
EffectResult dijun_1128_resist_boost_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int holder = ctx->find_pet_with_soulmark(owner, kDijunMarkId);
    if (holder < 0) {
        return EffectResult::kOk;    
    }
     
     
    ctx->add_resist_boost(owner, holder, BattleContext::ResistLayer::SoulMark,
                           0,  100,  100);
    return EffectResult::kOk;
}

 
SOUL_PROGRAM(kDijunMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1128_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_1128_aid_move_right,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &dijun_1128_resist_boost_round_start,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1128_array_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION,
                              &soulmark_1128_array_after_action,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION,
                              &soulmark_1128_array_after_action,
                               false,  false, SoulScope::STAGE)});
