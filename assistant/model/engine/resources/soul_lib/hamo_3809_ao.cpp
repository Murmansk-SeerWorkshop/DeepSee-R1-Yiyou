 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

constexpr int kHamoPetId = 3809;
constexpr int kMarkId = 1392;
constexpr int kFixedDamageChanceSite = 1;
constexpr int kElementDragon = 15;    

 
constexpr int kSuppressFlagKey = 38091001;    
constexpr int kAttackUsedKey = 38091002;      
constexpr int kWiredKey = 38091003;           
constexpr int kHandleAnomaly = 13921;         
constexpr int kHandleStatDrop = 13922;        

bool on_stage_is_hamo(BattleContext* ctx, int side) {
    return ctx && side >= 0 && side <= 1 && ctx->on_stage[side] >= 0
        && ctx->on_stage[side] < 6 && ctx->getPet(side).id == kHamoPetId;
}

 
bool foe_view_is_dragon(BattleContext* ctx, int side) {
    const int opp = 1 - side;
    const int (&view)[2] = ctx->ws.view_elementalAttributes[opp];
    return view[0] == kElementDragon || view[1] == kElementDragon;
}

 
void ensure_ao_wiring(BattleContext* ctx, int owner) {
    if (!ctx || ctx->plugin_storage.count(kWiredKey + owner)) {
        return;
    }
    ctx->plugin_storage.emplace(kWiredKey + owner, 1);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != 1 - owner || c->is_boss_challenge
                || !on_stage_is_hamo(c, owner)) {
                return;
            }
            if (ev.used_attribute) {
                 
                 
                c->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                   0,  1, kHandleAnomaly,
                                   true, EffectScope::ON_STAGE,  0,
                                   kMarkId, ImmunityTier::Ancient);
                c->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                                   0,  1, kHandleStatDrop,
                                   true, EffectScope::ON_STAGE,  0,
                                   kMarkId, ImmunityTier::Ancient);
            } else {
                c->plugin_storage[kAttackUsedKey + owner] = c->roundCount;
            }
        },
        WatcherScope::TEAM);

     
    ctx->register_default_damage_effect(
        DamagePhase::AMP, owner, DamageEffectCategory::AMP,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !on_stage_is_hamo(c, owner)) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.final <= 0) {
                return;
            }
            auto flag = c->plugin_storage.find(kSuppressFlagKey + owner);
            if (flag == c->plugin_storage.end()
                || any_int_or(flag->second) != 1) {
                return;
            }
            const int opp = 1 - owner;
            const int (&view)[2] = c->ws.view_elementalAttributes[d.defenderId];
            if (view[0] != kElementDragon && view[1] != kElementDragon) {
                return;
            }
            d.addPct -= 25;
            d.final = d.final * 75 / 100;
        });
}

 
EffectResult ao_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ensure_ao_wiring(ctx, owner);
    return EffectResult::kOk;
}

 
EffectResult ao_suppress_move_right(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !on_stage_is_hamo(ctx, owner)) {
        return EffectResult::kOk;
    }
    ensure_ao_wiring(ctx, owner);
    const int hit = roll_soul_percent(*ctx, kMarkId, 0, owner, 1 - owner, 50) ? 1 : 0;
    ctx->plugin_storage[kSuppressFlagKey + owner] = hit;
    if (hit && foe_view_is_dragon(ctx, owner)) {
         
        ctx->ws.preemptive_level[1 - owner] -= 1;
    }
    return EffectResult::kOk;
}

 
EffectResult ao_physique_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !on_stage_is_hamo(ctx, owner)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = 1;
    }
    const int lost = std::max(0, max_hp - self.hp);
    const int steps = std::min(10, lost * 10 / max_hp);
     
    const int taken_reduce = std::max(0, 50 - 10 * steps);
    if (taken_reduce > 0) {
        int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
        for (int i = 0; i < 4; ++i) {
            if (slots[i] == 0) {
                slots[i] = taken_reduce;
                break;
            }
        }
    }
     
    ctx->ws.damage_add_pct[owner] += static_cast<float>(50 + 10 * steps);
    return EffectResult::kOk;
}

 
 
 
EffectResult ao_phase_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || ctx->is_boss_challenge) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !on_stage_is_hamo(ctx, owner) || !g_core
        || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    auto armed = ctx->plugin_storage.find(kAttackUsedKey + owner);
    if (armed == ctx->plugin_storage.end()
        || any_int_or(armed->second) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.erase(armed);
     
    const int opp = 1 - owner;
    const int amount = choose_soul_range(*ctx, kMarkId, kFixedDamageChanceSite, owner, opp, 150, 300);
    g_core->fixed_damage(ctx, opp, amount);
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &ao_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &ao_suppress_move_right,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &ao_physique_round_start,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVER_DEATH, &ao_phase_end_tick,
                               false,  false, SoulScope::STAGE,
                               true),
              SoulMarkNodeRef(State::BATTLE_SECOND_MOVER_DEATH, &ao_phase_end_tick,
                               false,  false, SoulScope::STAGE,
                               true)});
