 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <effects/pink_damage_pipeline.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 1864;
constexpr int kPreemptFallback = 1;     
constexpr int kPinkCutFallback = 30;    
constexpr int kThresholdFallback = 300;   
constexpr int kBigCutFallback = 50;     
constexpr int kDrainDenomFallback = 3;  

 
struct K383Runtime {
    int boost_round = -1;       
    int opp_attack_round = -1;  
    int big_hit_round = -1;     
    int small_hit_round = -1;   
};

K383Runtime& k383_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = K383Runtime{};
    }
    return std::any_cast<K383Runtime&>(storage[kMarkId]);
}

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

bool holder_onstage(BattleContext* ctx, int owner) {
    return onstage_has_soul_mark(ctx, owner, kMarkId);
}

bool boss_battle(const BattleContext* ctx) {
    return ctx && ctx->is_boss_challenge;
}

 
constexpr int kWiredKeyBase = 990383000;    

void ensure_wiring(BattleContext* ctx, int owner) {
    if (!ctx || ctx->plugin_storage.count(kWiredKeyBase + owner)) {
        return;
    }
    ctx->plugin_storage.emplace(kWiredKeyBase + owner, 1);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != 1 - owner || boss_battle(c)
                || !holder_onstage(c, owner)) {
                return;
            }
            if (!ev.used_attribute) {
                k383_runtime(c, owner).opp_attack_round = c->roundCount;
            }
        },
        WatcherScope::TEAM);

     
    {
        const HostRow row = host_row(ctx, SoulNodeArgs{owner}, kMarkId);
        const int cut = db_at(row, 1, kPinkCutFallback);
        ctx->register_default_pink_effect(
            PinkDamagePhase::REDUCE_EXTRA, owner,
            [owner, cut](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || boss_battle(c)
                    || !holder_onstage(c, owner)) {
                    return;
                }
                PinkDamageResolved& p = c->resolvedPink;
                if (p.target != bucket_owner || p.final <= 0) {
                    return;
                }
                const K383Runtime& rt = k383_runtime(c, owner);
                if (rt.opp_attack_round < 0 || rt.opp_attack_round != c->roundCount) {
                    return;    
                }
                p.final = p.final * (100 - cut) / 100;
            });
    }

     
    {
        const HostRow row = host_row(ctx, SoulNodeArgs{owner}, kMarkId);
        const int cut = db_at(row, 3, kBigCutFallback);
        ctx->register_default_damage_effect(
            DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
            [owner, cut](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner || boss_battle(c)
                    || !holder_onstage(c, owner)) {
                    return;
                }
                DamageSnapshot& d = c->resolvedDamage;
                if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                    return;
                }
                const K383Runtime& rt = k383_runtime(c, owner);
                 
                if (rt.big_hit_round < 0 || rt.big_hit_round != c->roundCount - 1) {
                    return;    
                }
                d.reduce_general(cut);
            });
    }

     
     
     
     
     
     
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || boss_battle(c)
                || !holder_onstage(c, owner)) {
                return;
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != 1 - owner || d.defenderId != owner || !d.isRed
                || d.final <= 0) {
                return;
            }
            const HostRow row = host_row(c, SoulNodeArgs{owner}, kMarkId);
            const int threshold = db_at(row, 2, kThresholdFallback);
            K383Runtime& rt = k383_runtime(c, owner);
            if (d.base > threshold) {
                rt.big_hit_round = c->roundCount;
            } else if (d.base < threshold) {
                rt.small_hit_round = c->roundCount;
            }
        });
}

 
EffectResult k383_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return EffectResult::kOk;
    }
    ensure_wiring(ctx, a.owner);
    return EffectResult::kOk;
}

 
EffectResult k383_round_start(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !holder_onstage(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            k383_runtime(ctx, owner).boost_round = ctx->roundCount;
            return EffectResult::kOk;
        }
    }
    return EffectResult::kOk;
}

 
EffectResult k383_fmr(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !holder_onstage(ctx, a.owner)) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    const K383Runtime& rt = k383_runtime(ctx, owner);
    if (rt.boost_round < 0 || rt.boost_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int preempt = db_at(row, 0, kPreemptFallback);
    if (preempt > 0) {
        ctx->ws.preemptive_level[owner] += preempt;
    }
    return EffectResult::kOk;
}

 
EffectResult k383_round_end_drain(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !holder_onstage(ctx, owner)) {
        return EffectResult::kOk;
    }
    const K383Runtime& rt = k383_runtime(ctx, owner);
    if (rt.small_hit_round < 0 || rt.small_hit_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const int opp = 1 - owner;
    ElfPet& foe = ctx->getPet(opp);
    if (foe.hp <= 0 || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, kMarkId);
    const int denom = db_at(row, 5, kDrainDenomFallback);
    if (denom <= 0) {
        return EffectResult::kOk;
    }
    (void)absorb_hp::take(ctx, owner, opp, resolve_pet_max_hp(foe) / denom, DamageKind::PERCENT_VALUE);
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(kMarkId,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k383_enter,
                         false,  true, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_START, &k383_round_start,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k383_fmr,
                         false,  false, SoulScope::STAGE,
                         true),
              SOUL_NODE(State::BATTLE_ROUND_END, &k383_round_end_drain,
                         false,  false, SoulScope::STAGE,
                         true)});
