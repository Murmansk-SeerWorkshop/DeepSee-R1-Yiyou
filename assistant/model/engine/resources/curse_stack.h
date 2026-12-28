#ifndef CURSE_STACK_H
#define CURSE_STACK_H

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include <any>
#include <cstdint>
#include <map>

#include <abnormal-system/abnormal-types.h>
#include <fsm/battleContext.h>
#include <plugin/core_api.h>
#include <numerical-calculation/calculation.h>    

 
constexpr int kCurseAmpPctPerStack = 5;      
constexpr int kCurseReducePctPerStack = 5;   
constexpr int kCurseFloorPctPerStack = 3;    
constexpr int kCurseControlImmuneStacks = 10;   

 
 
 
 
 
 
 
 
 
 

struct CurseState {
    int stacks = 0;
};

namespace curse_stack_detail {
     
    constexpr int kCurseStorageKey = 990237801;
     
    constexpr int kWiredFlagKey = 990237802;
    constexpr int kFloorFlagBase = 990237810;    

     
     
    inline uint64_t control_anomaly_mask() {
        uint64_t mask = 0;
        for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
            if (is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
                mask |= (1ULL << id);
            }
        }
        return mask;
    }
}

 

 
 
inline CurseState& curse_state_of_slot(BattleContext* ctx, int side, int slot) {
    using namespace curse_stack_detail;
    auto& storage = ctx->seerRobot[side].elfPets[slot].soulmark_storage;
    auto it = storage.find(kCurseStorageKey);
    if (it == storage.end()) {
        storage.emplace(kCurseStorageKey, CurseState{});
        it = storage.find(kCurseStorageKey);
    }
    return std::any_cast<CurseState&>(it->second);
}

inline int get_curse_stacks_slot(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5) {
        return 0;
    }
    return curse_state_of_slot(ctx, side, slot).stacks;
}

 
inline int get_curse_stacks(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    return get_curse_stacks_slot(ctx, side, ctx->on_stage[side]);
}

 
 
 
inline void add_curse_stacks_slot(BattleContext* ctx, int side, int slot, int delta) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot > 5 || delta <= 0) {
        return;
    }
    CurseState& cs = curse_state_of_slot(ctx, side, slot);
    const bool was_immune = cs.stacks >= kCurseControlImmuneStacks;
    cs.stacks += delta;
    if (!was_immune && cs.stacks >= kCurseControlImmuneStacks && ctx->on_stage[side] == slot) {
         
        ctx->grant_immunity(side, ImmunityType::ANOMALY,  ~0ULL,
                           curse_stack_detail::control_anomaly_mask(),
                            0,
                            curse_stack_detail::kCurseStorageKey,
                            false, EffectScope::ON_STAGE);
    }
}

inline void add_curse_stacks(BattleContext* ctx, int side, int delta) {
    if (!ctx || side < 0 || side > 1) {
        return;
    }
    add_curse_stacks_slot(ctx, side, ctx->on_stage[side], delta);
}

 

 












inline void ensure_curse_wiring(BattleContext* ctx, const CoreApi* core) {
    if (!ctx) {
        return;
    }
    using namespace curse_stack_detail;
    if (!core || !core->roll_legacy_gate) throw std::logic_error("curse chance requires the core API");
    const auto roll_floor = core->roll_legacy_gate;
    if (ctx->plugin_storage.count(kWiredFlagKey)) {
        return;    
    }
    ctx->plugin_storage[kWiredFlagKey] = true;

     
    for (int owner = 0; owner < 2; ++owner) {
        ctx->register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || d.final <= 0) {
                    return;
                }
                const int n = get_curse_stacks(c, bucket_owner);
                if (n > 0) {
                    d.addPct += n * kCurseAmpPctPerStack;
                    d.final = checked_pct_mul(d.final, n * kCurseAmpPctPerStack,
                                              "curse 诅咒层增伤");
                }
            }, BattleCallbackCopy::Audited);
        ctx->register_default_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                const int n = get_curse_stacks(c, bucket_owner);
                if (n > 0) {
                    d.reduce_general(n * kCurseReducePctPerStack);
                }
            }, BattleCallbackCopy::Audited);
        ctx->register_default_damage_effect(
             
             
            DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::AMP,
            [roll_floor](BattleContext* c, int bucket_owner) {
                DamageSnapshot& d = c->resolvedDamage;
                if (d.attackerId != bucket_owner || !d.isRed || d.final < 0) {
                    return;
                }
                 
                const int flag_key = kFloorFlagBase + bucket_owner;
                bool forced = false;
                if (c->plugin_storage.count(flag_key)) {
                    forced = std::any_cast<bool>(c->plugin_storage[flag_key]);
                    c->plugin_storage[flag_key] = false;    
                }
                if (c->ws.skill_type_view[bucket_owner] == static_cast<int>(SkillType::Attribute)) {
                    return;    
                }
                if (!forced) {
                    const int n = get_curse_stacks(c, bucket_owner);
                     
                    forced = n > 0 && roll_floor(c, n * kCurseFloorPctPerStack, 100,
                        chance_site(ChanceSiteKind::Weighted, kCurseStorageKey, 0, bucket_owner, d.defenderId),
                        ChanceSingleton::ConsumeDraw);
                }
                if (!forced) {
                    return;
                }
                const int defender = d.defenderId;
                if (defender < 0 || defender > 1) {
                    return;
                }
                const int max_hp = c->seerRobot[defender].elfPets[c->on_stage[defender]]
                                     .numericalBase[NumericalPropertyIndex::HP];
                if (d.final < max_hp) {
                    d.final = max_hp;
                }
            }, BattleCallbackCopy::Audited);
    }

     
     
    ctx->invalid_skill_damage_hooks.push_back(
        [roll_floor](BattleContext* c, int attacker) -> bool {
            const int n = get_curse_stacks(c, attacker);
            if (n <= 0 || !roll_floor(c, n * kCurseFloorPctPerStack, 100,
                    chance_site(ChanceSiteKind::Weighted, kCurseStorageKey, 1, attacker, 1 - attacker),
                    ChanceSingleton::ConsumeDraw)) {
                return false;
            }
            c->plugin_storage[curse_stack_detail::kFloorFlagBase + attacker] = true;
            return true;
        });

     
    for (int side = 0; side < 2; ++side) {
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, side, ctx->roundCount,  0,
             false,
            [](BattleContext* wctx, const BattleEvent& ev) {
                if (!wctx || ev.actor < 0 || ev.actor > 1) {
                    return;
                }
                if (get_curse_stacks(wctx, ev.actor) < kCurseControlImmuneStacks) {
                    return;
                }
                 
                wctx->grant_immunity(ev.actor, ImmunityType::ANOMALY,  ~0ULL,
                                    curse_stack_detail::control_anomaly_mask(),
                                     0,
                                     curse_stack_detail::kCurseStorageKey,
                                     false, EffectScope::ON_STAGE);
            },
            WatcherScope::TEAM);
    }
}

#endif  
