 
 
 
#include "common.h"
#include "life119.hpp"

namespace {

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kPuniMarkId = 1038;
constexpr int kPuniSkillSlots = 5;
 
 
constexpr int kPuniStatCount = BattleContext::kAbilityLevelSlotCount;

 
struct PuniSnapshot {
    bool valid = false;
    int hp = 0;
    int pp[kPuniSkillSlots] = {0, 0, 0, 0, 0};
    int levels[kPuniStatCount] = {};
};

struct LunhuiRuntime {
    bool watcher_armed = false;     
    bool consumed = false;          
    bool pending_restore = false;   
    PuniSnapshot snapshot;          
};

LunhuiRuntime& lunhui_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kPuniMarkId)) {
        storage[kPuniMarkId] = LunhuiRuntime{};
    }
    auto& state = std::any_cast<LunhuiRuntime&>(storage[kPuniMarkId]);
    if (auto flag = life119::take_spent(storage)) {
        state.consumed = *flag;
        state.pending_restore = false;
    }
    return state;
}

 
 
bool in_opponent_action_half(const BattleContext* ctx, int owner, int state_val) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    const int first_start = static_cast<int>(State::BATTLE_FIRST_ACTION_START);
    const int first_end = static_cast<int>(State::BATTLE_FIRST_EXTRA_ACTION);
    const int second_start = static_cast<int>(State::BATTLE_SECOND_ACTION_START);
    const int second_end = static_cast<int>(State::BATTLE_SECOND_EXTRA_ACTION);
    if (ctx->is_second_mover(owner)) {
        return state_val >= first_start && state_val <= first_end;
    }
    return state_val >= second_start && state_val <= second_end;
}

 
 
 
 
bool onstage_pet_has_puni_mark(BattleContext* ctx, int owner) {
    if (owner < 0 || owner > 1) {
        return false;
    }
    const ElfPet& on_stage_pet = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    return on_stage_pet.soulMark.id == kPuniMarkId;
}

 
EffectResult soulmark_1038_arm_lunhui(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    LunhuiRuntime& rt = lunhui_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
            if (ev.target != owner || !onstage_pet_has_puni_mark(wctx, owner)) return;
            ElfPet& self = wctx->getPet(owner);
            if (self.hp > 0) return;
            LunhuiRuntime& lun = lunhui_runtime(wctx, owner);
             
            if (lun.pending_restore) {
                self.hp = 1;
                return;
            }
            if (lun.consumed || ev.actor != 1 - owner ||
                !in_opponent_action_half(wctx, owner, ev.state)) return;
            lun.consumed = true;
            lun.pending_restore = true;
            self.hp = 1;
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
EffectResult soulmark_1038_snapshot(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    LunhuiRuntime& rt = lunhui_runtime(ctx, owner);
    if (rt.consumed) {
        return EffectResult::kOk;   
    }
    PuniSnapshot& snap = rt.snapshot;
    snap.valid = true;
    snap.hp = self.hp;
    for (int i = 0; i < kPuniSkillSlots; ++i) {
        snap.pp[i] = self.skills[i].pp;
    }
    for (int i = 0; i < kPuniStatCount; ++i) {
        snap.levels[i] = ctx->ability_levels[owner][i];    
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_1038_restore(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    LunhuiRuntime& rt = lunhui_runtime(ctx, owner);
    if (!rt.pending_restore) {
        return EffectResult::kOk;
    }
    rt.pending_restore = false;
    ElfPet& self = ctx->getPet(owner);
    const PuniSnapshot& snap = rt.snapshot;
    if (!snap.valid || self.hp <= 0) {
        return EffectResult::kOk;   
    }
     
    self.hp = std::min(snap.hp, self.numericalBase[NumericalPropertyIndex::HP]);
    for (int i = 0; i < kPuniSkillSlots; ++i) {
        self.skills[i].pp = snap.pp[i];
    }
    for (int i = 0; i < kPuniStatCount; ++i) {
        ctx->ability_levels[owner][i] = snap.levels[i];
         
         
        ctx->ws.view_levels[owner][i] = snap.levels[i];
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
struct VoidRuntime {
    bool watcher_armed = false;
};

VoidRuntime& void_runtime(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    constexpr int kVoidSlotKey = kPuniMarkId * 100 + 90;   
    if (!storage.count(kVoidSlotKey)) {
        storage[kVoidSlotKey] = VoidRuntime{};
    }
    return std::any_cast<VoidRuntime&>(storage[kVoidSlotKey]);
}

EffectResult soulmark_1038_arm_void(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    VoidRuntime& rt = void_runtime(ctx, owner);
    if (rt.watcher_armed) {
        return EffectResult::kOk;
    }
    rt.watcher_armed = true;
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* wctx, const BattleEvent& ev) {
             
            if (ev.target != owner || ev.actor == owner) {
                return;
            }
            if (!onstage_pet_has_puni_mark(wctx, owner)) {
                return;
            }
             
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
             
             
            wctx->grant_immunity(owner, ImmunityType::DAMAGE, attack_damage_coverage(),
                                  0,  0,
                                  0,  false,
                                 EffectScope::ON_STAGE,  1,
                                  kPuniMarkId);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_1038_element(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    auto& presence = ctx->getPet(owner).on_stage_storage;
    constexpr int kPresenceKey = kPuniMarkId * 100 + 92;
    if (presence.count(kPresenceKey)) {
        return EffectResult::kOk;
    }
    presence[kPresenceKey] = true;
    const int opp = ctx->opponent(owner);
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;   
    }
    if (g_core->seal_skill) {
         
        g_core->seal_skill(ctx,  owner,  opp,  kPuniMarkId,
                            true,  true,  1,
                            0,  false,
                            -1, EffectScope::ON_STAGE,  false,
                            100,  false);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_1038_energy(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
    const int lost = max_hp > 0 ? max_hp - self.hp : 0;
    if (lost <= 0) {
        return EffectResult::kOk;   
    }
     
    g_core->deal_pink_damage(ctx, ctx->opponent(owner), lost / 2,
                             DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
EffectResult soulmark_1038_life(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp > 0 && g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, max_hp / 4);   
    }
     
    ChanceOption candidates[kPuniSkillSlots];
    int n = 0;
    for (int i = 0; i < kPuniSkillSlots; ++i) {
        const Skills& sk = self.skills[i];
        if (sk.pp >= 0 && sk.pp < sk.maxPP) {
            candidates[n++] = {i, 1};
        }
    }
    for (int picked = 0; picked < 2 && n > 0; ++picked) {
        const int slot = choose_soul_slot(*ctx, kPuniMarkId, 0, owner, owner,
            std::span<const ChanceOption>(candidates, static_cast<std::size_t>(n)));
        Skills& sk = self.skills[slot];
        ++sk.pp;
        if (sk.pp > sk.maxPP) {
            sk.pp = sk.maxPP;
        }
        auto* chosen = std::find_if(candidates, candidates + n,
                                    [slot](const ChanceOption& option) { return option.id == slot; });
        *chosen = candidates[--n];   
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_1038_eternal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->grant_guaranteed_first) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& opp = ctx->getPet(ctx->opponent(owner));
    if (self.hp <= 0 || opp.hp <= 0) {
        return EffectResult::kOk;
    }
    if (self.hp > opp.hp) {
        g_core->grant_guaranteed_first(ctx, owner,  1);   
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_1038_holy(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    auto& presence = ctx->getPet(owner).on_stage_storage;
    constexpr int kPresenceKey = kPuniMarkId * 100 + 91;
    if (presence.count(kPresenceKey)) {
        return EffectResult::kOk;
    }
    presence[kPresenceKey] = true;
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  0,  0,
                         false, EffectScope::ON_STAGE);
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                         0,  0,  0,
                         false, EffectScope::ON_STAGE);
    return EffectResult::kOk;
}

 


     
     
     
     
     

 
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
     
    SOUL_PROGRAM(kPuniMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1038_arm_lunhui,
                          false,  false, SoulScope::STAGE,  true),
         SoulMarkNodeRef(State::OPERATION_PROTECTION_MECHANISM_1, &soulmark_1038_snapshot,
                          false,  false, SoulScope::STAGE,  true),
         SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2, &soulmark_1038_restore,
                          false,  false, SoulScope::STAGE,  true),
         SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1038_arm_void,
                          false,  false, SoulScope::STAGE,  true),
         SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1038_element,
                          false,  true, SoulScope::STAGE,  true),
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1038_energy,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1038_life,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1038_eternal,
                          false,  false, SoulScope::STAGE,  true),
         SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1038_holy,
                          false,  true)});

}   
