 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "../entry_window.h"
#include "common.h"

namespace {

constexpr int kChaosSorensenMarkId = 1011;
 
 
constexpr int kCombatStatCount = 6;    
 
 
constexpr int kBlockChancePct = 50;     
constexpr int kBlockReducePct = 50;     
constexpr int kLockRounds = 2;          

 
 
constexpr int kWindowFirstState = static_cast<int>(State::BATTLE_ROUND_START);
constexpr int kWindowLastState = static_cast<int>(State::BATTLE_ROUND_END);

 
struct ChaosSorensenRuntime {
    bool stat_watcher_armed = false;    
};

ChaosSorensenRuntime& chaos_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kChaosSorensenMarkId)) {
        storage[kChaosSorensenMarkId] = ChaosSorensenRuntime{};
    }
    return std::any_cast<ChaosSorensenRuntime&>(storage[kChaosSorensenMarkId]);
}

 
 
 
 
bool onstage_has_chaos_mark(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    const ElfPet& on_stage_pet = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    return on_stage_pet.soulMark.id == kChaosSorensenMarkId;
}

 
bool self_has_stat_boost(BattleContext* ctx, int owner) {
    for (int i = 0; i < kCombatStatCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            return true;
        }
    }
    return false;
}

 
 
 
 
 
 
 
int suppress_opponent_levels(BattleContext* ctx, int owner) {
    if (!ctx || !g_core || !g_core->stat_change || owner < 0 || owner > 1) {
        return 0;
    }
    const int opp = ctx->opponent(owner);
    int pressed = 0;
    for (int i = 0; i < kCombatStatCount; ++i) {
        const int delta = ctx->ability_levels[owner][i] - ctx->ability_levels[opp][i];
        if (delta >= 0) {
            continue;    
        }
        if (g_core->stat_change(ctx, opp, i, delta) == StatChangeResult::SUCCESS) {
            ++pressed;
        }
    }
    return pressed;
}

 
void on_stat_changed_recheck(BattleContext* ctx, int owner) {
    if (!onstage_has_chaos_mark(ctx, owner)) {
        return;    
    }
    suppress_opponent_levels(ctx, owner);
}

 
EffectResult soulmark_1011_on_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int opp = ctx->opponent(owner);
    if (!g_core || !g_core->clear_stat_boosts || !g_core->seal_skill) {
        return EffectResult::kOk;
    }

     
     
    if (g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;
    }

     
     
     
     
     
     
    ctx->grant_immunity(opp, ImmunityType::STAT_BOOST, coverage_all(),  0,
                         kLockRounds + entry_window::first(ctx) - ctx->roundCount,  0,
                         false, EffectScope::TEAM,
                         0,  kChaosSorensenMarkId,
                        ImmunityTier::Modern,
                        [owner, epoch = ctx->watcher_valid_id[owner]](const BattleContext* c, int) {
                            return c->watcher_valid_id[owner] == epoch;
                        }, nullptr,  true);

     
     
     
     
     
     
    g_core->seal_skill(ctx,  owner,  opp,  kChaosSorensenMarkId,
                        true,  false,  1,
                        0,  true,  -1,
                       EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
EffectResult soulmark_1011_arm_stat_watcher(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ChaosSorensenRuntime& rt = chaos_runtime(ctx, owner);
    if (rt.stat_watcher_armed) {
        return EffectResult::kOk;
    }
    rt.stat_watcher_armed = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_CHANGED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
             
             
            if (ev.state < kWindowFirstState || ev.state > kWindowLastState) {
                return;
            }
             
             
            on_stat_changed_recheck(wctx, owner);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult soulmark_1011_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }

     
     
     
    suppress_opponent_levels(ctx, owner);

     
    if (self_has_stat_boost(ctx, owner)) {
        return EffectResult::kOk;
    }
     
     
     
     
     
     
     
     
     
     
    if (roll_soul_percent(*ctx, kChaosSorensenMarkId, 0, owner, owner, kBlockChancePct)) {
         
         
         
        ctx->grant_immunity(owner, ImmunityType::DAMAGE, attack_damage_coverage(),
                             0,  1,  0,
                             false, EffectScope::ON_STAGE,
                             1,  kChaosSorensenMarkId);
    } else {
         
         
         
        int(&slots)[4] = ctx->ws.damage_reduce_add[owner];
        for (int i = 0; i < 4; ++i) {
            if (slots[i] == 0) {
                slots[i] = kBlockReducePct;
                break;
            }
        }
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_1011_round_end_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->heal_amount || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    suppress_opponent_levels(ctx, owner);

    if (!self_has_stat_boost(ctx, owner)) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
     
     
    const int lost_hp = std::max(0, max_hp - self.hp);
    const int cap = std::min(max_hp / 3, lost_hp);
    if (cap <= 0) {
        return EffectResult::kOk;
    }
     
    const int hp_before = self.hp;
    g_core->heal_amount(ctx, owner, cap);    
    const int healed = self.hp - hp_before;
    if (healed <= 0) {
        return EffectResult::kOk;    
    }
    g_core->deal_pink_damage(ctx, ctx->opponent(owner), healed, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
SOUL_PROGRAM(kChaosSorensenMarkId,
    {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1011_on_enter,
                      false,  true, SoulScope::STAGE,  true),
     SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1011_arm_stat_watcher,
                      false,  true, SoulScope::STAGE,  true),
     SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1011_round_start,
                      false,  false),
     SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1011_round_end_heal,
                      false,  false)});

}   
