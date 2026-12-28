 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "common.h"

namespace {

constexpr int kDiwangPetId = 3512;
constexpr int kMarkId = 1106;

 
 
constexpr int kWatchersKey = 35120200;       
constexpr int kWindowArmedKey = 35120202;    
constexpr int kWindowEndKey = 35120212;      
constexpr int kReflectGuardKey = 35120214;   
constexpr int kSelfDestructMarkKey = 35120208;  
constexpr int kLegacyPendingKey = 35120205;  
constexpr int kLegacyEndKey = 35120206;      
constexpr int kLegacyPinkKey = 35120216;     

 
constexpr int kHandleAnomaly = 11061;

bool window_active(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
    auto armed = ctx->plugin_storage.find(kWindowArmedKey + side);
    auto end = ctx->plugin_storage.find(kWindowEndKey + side);
    return armed != ctx->plugin_storage.end()
        && end != ctx->plugin_storage.end()
        && any_int_or(end->second) >= ctx->roundCount;
}

bool legacy_active(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return false;
    }
     
    auto end = ctx->getPet(side).on_stage_storage.find(kLegacyEndKey);
    return end != ctx->getPet(side).on_stage_storage.end() && any_int_or(end->second) >= ctx->roundCount;
}

bool on_stage_is_diwang(BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->on_stage[side] >= 0
        && ctx->on_stage[side] < 6 && ctx->getPet(side).id == kDiwangPetId;
}

 
void diwang_replacement(BattleContext* c, int s) {
    if (c->currentState != State::CHOOSE_AFTER_DEATH || !on_stage_is_diwang(c,s)) return;
    auto& mem = c->plugin_storage;
    if (!mem.count(kWindowArmedKey + s)) {
        mem[kWindowArmedKey + s] = 1;
        mem[kWindowEndKey + s] = entry_window::first(c) + 1;
    }
    int left = any_int_or(mem[kWindowEndKey + s]) - entry_window::first(c) + 1;
    if (left > 0)
        entry_window::immune(c, s, ImmunityType::ANOMALY, left, kMarkId, true,
                             kHandleAnomaly, 0, -1, ImmunityTier::Ancient);
}

 
void grant_window_anomaly_immunity(BattleContext* ctx, int owner, int rounds) {
    if (rounds <= 0) {
        return;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds, kHandleAnomaly,
                         true, EffectScope::ON_STAGE,  0,
                         kMarkId, ImmunityTier::Ancient);
}

void arm_first_entrance_window(BattleContext* ctx, int owner, int first) {
    ctx->plugin_storage[kWindowArmedKey + owner] = 1;
    ctx->plugin_storage[kWindowEndKey + owner] = first + 1;    
    grant_window_anomaly_immunity(ctx, owner, first + 2 - ctx->roundCount);
}

 
 
 
 
 
 
void diwang_on_hp_exhausted(BattleContext* c, int side, const BattleEvent& ev) {
    const int slot = c->on_stage[side];
    if (slot < 0 || slot >= 6) {
        return;
    }
    if (c->seerRobot[side].elfPets[slot].id != kDiwangPetId || slot != c->on_stage[side]) {
        return;
    }
    if (!window_active(c, side)) {
        return;
    }
    if (c->plugin_storage.count(kReflectGuardKey + side)) {
        return;    
    }
     
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(c, side, 1);
    }
    if (c->seerRobot[side].elfPets[slot].hp <= 0) {
        return;    
    }
     
     
     
    if (!c->is_boss_challenge && g_core && g_core->deal_pink_damage) {
        const BattleContext::LastLandedHit& hit = c->last_landed_hit[side][slot];
        const int actor = hit.actor;
        if (hit.valid && hit.amount > 0 && actor >= 0 && actor <= 1 && actor != side
            && (hit.kind == static_cast<int>(DamageKind::NORMAL)
                || hit.kind == static_cast<int>(DamageKind::ATTRIBUTE))) {
            c->plugin_storage[kReflectGuardKey + side] = 1;
            g_core->deal_pink_damage(c, actor, hit.amount, DamageKind::FIXED, side);
             
            if (g_core->defeat_pet
                && c->seerRobot[actor].elfPets[c->on_stage[actor]].hp <= 0) {
                g_core->defeat_pet(c, actor, c->on_stage[actor], side, DefeatCause::DAMAGE);
            }
            c->plugin_storage.erase(kReflectGuardKey + side);
        }
    }
}

 
EffectResult diwang_legacy_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !legacy_active(ctx, owner)) {
        return EffectResult::kOk;
    }
    int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
    for (int i = 0; i < 4; ++i) {
        if (slots[i] == 0) {
            slots[i] = 50;
            break;
        }
    }
    return EffectResult::kOk;
}

 
void ensure_legacy_pink_hook(BattleContext* ctx, int owner) {
    if (!ctx || ctx->plugin_storage.count(kLegacyPinkKey + owner)) {
        return;
    }
    ctx->plugin_storage.emplace(kLegacyPinkKey + owner, 1);
    ctx->register_default_pink_effect(
        PinkDamagePhase::REDUCE_EXTRA, owner,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            PinkDamageResolved& p = c->resolvedPink;
            if (p.target != owner || p.final <= 0 || p.tier != PinkDamageTier::FIXED) {
                return;
            }
            if (!legacy_active(c, owner)) {
                return;
            }
            p.final /= 2;
        });
}

 
void grant_legacy_package(BattleContext* ctx, int owner, int start) {
    ctx->getPet(owner).on_stage_storage[kLegacyEndKey] = start + 1;
     
    Effect e(1106, 0, owner,  2, EffectArgs(std::vector<int>{owner}),
             &diwang_legacy_round_start);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_START, owner, 2,
                                                 start);
    ce->source_id_ = kMarkId;
    ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
    ensure_legacy_pink_hook(ctx, owner);
}

 
EffectResult diwang_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int host_slot = ctx->find_mark_in_roster(owner, kMarkId);
    if (host_slot < 0) {
        return EffectResult::kOk;    
    }

    if (!ctx->plugin_storage.count(kWatchersKey + owner)) {
        ctx->plugin_storage.emplace(kWatchersKey + owner, 1);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.actor != owner) {
                    return;
                }
                ElfPet& entrant = c->seerRobot[owner].elfPets[c->on_stage[owner]];
                if (entrant.id == kDiwangPetId && ev.switch_cause != int(SwitchCause::DEATH)) {
                    if (!c->plugin_storage.count(kWindowArmedKey + owner)) {
                        arm_first_entrance_window(c, owner, entry_window::first(c, ev));    
                    } else if (window_active(c, owner)) {
                         
                        auto end = c->plugin_storage.find(kWindowEndKey + owner);
                        const int remaining =
                            any_int_or(end->second) - c->roundCount + 1;
                        grant_window_anomaly_immunity(c, owner, remaining);
                    }
                }
                 
                 
                auto pend = c->plugin_storage.find(kLegacyPendingKey + owner);
                if (pend != c->plugin_storage.end()
                    && any_int_or(pend->second) == 1) {
                    c->plugin_storage.erase(pend);
                     
                    const int start = c->roundCount + (ev.switch_cause == int(SwitchCause::DEATH));
                    grant_legacy_package(c, owner, start);
                }
            },
            WatcherScope::TEAM);

         
         
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
             false,
            [owner, host_slot](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.target != owner || ev.slot != host_slot) {
                    return;
                }
                c->plugin_storage.erase(kSelfDestructMarkKey + owner);
                if (c->is_boss_challenge) {
                    return;
                }
                c->plugin_storage[kLegacyPendingKey + owner] = 1;
            },
            WatcherScope::TEAM);

         
        ctx->event_center_.register_watcher(
            EventType::EVENT_HP_EXHAUSTED, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.target != owner) {
                    return;
                }
                diwang_on_hp_exhausted(c, owner, ev);
            },
            WatcherScope::TEAM);
    }

     
    if (!ctx->plugin_storage.count(kWindowArmedKey + owner)
        && ctx->on_stage[owner] == host_slot && on_stage_is_diwang(ctx, owner)) {
        arm_first_entrance_window(ctx, owner, ctx->roundCount);
    }
    return EffectResult::kOk;
}

 
EffectResult diwang_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !on_stage_is_diwang(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (!window_active(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += 2;
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult diwang_self_destruct_mark_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !on_stage_is_diwang(ctx, owner)) {
        return EffectResult::kOk;
    }
    auto mark = ctx->plugin_storage.find(kSelfDestructMarkKey + owner);
    if (mark == ctx->plugin_storage.end()) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(mark);
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
    self.hp = 0;    
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &diwang_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &diwang_move_right,
                               false,  false, SoulScope::STAGE,
                               true),
              SoulMarkNodeRef(State::BATTLE_SECOND_MOVER_DEATH,
                              &diwang_self_destruct_mark_tick,
                               false,  false, SoulScope::STAGE)});

SOUL_MARK_HOOKS(kMarkId, diwang_replacement, nullptr);
