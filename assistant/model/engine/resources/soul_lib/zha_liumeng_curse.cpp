 
 
 
#include "common.h"
#include "ade_461c430c_hope.h"
#include "../curse_stack.h"

namespace {

 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kZhaMarkId = 2378;

void zha_register_defeated_max_hp_cut(BattleContext* ctx, int owner, int zha_slot);
EffectResult zha_before_hit(BattleContext*, const EffectArgs&);
constexpr int kChainKills = kZhaMarkId * 100 + 93;
constexpr int kHealRound = kZhaMarkId * 100 + 94;

EffectResult soulmark_2378_arm_zhaxikes(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int zha_slot = ctx->find_pet_with_soulmark(owner, kZhaMarkId);
    if (zha_slot < 0) {
        return EffectResult::kOk;    
    }
    auto& zha_storage = ctx->seerRobot[owner].elfPets[zha_slot].soulmark_storage;
    constexpr int kSlotKey = kZhaMarkId * 100 + 91;
    if (zha_storage.count(kSlotKey)) {
        return EffectResult::kOk;    
    }
    zha_storage[kSlotKey] = true;
    ensure_curse_wiring(ctx, g_core);    

     
    zha_register_defeated_max_hp_cut(ctx, owner, zha_slot);

     
     
    for (State st : {State::BATTLE_FIRST_BEFORE_SKILL_HIT, State::BATTLE_SECOND_BEFORE_SKILL_HIT}) {
        Effect wrapper(kZhaMarkId * 100 + 90, 0, 1 - owner, -1,
                       EffectArgs(std::vector<int>{owner, 1 - owner, zha_slot}), &zha_before_hit);
        auto ce = std::make_unique<ContinuousEffect>(wrapper, st, 1 - owner, -1, ctx->roundCount);
        ce->source_id_ = kZhaMarkId;
        ce->scope_ = EffectScope::TEAM;
        ctx->register_soulmark_effect(st, 1 - owner, std::move(ce));
    }

     
    const int enemy = 1 - owner;
    int instant_kill_pets = 0;
    for (int slot = 0; slot < 6; ++slot) {
        const CommonTrait& trait = ctx->seerRobot[enemy].elfPets[slot].commonTrait;
        if (trait.effect_id == 32 || trait.effect_id == 151 || trait.name == "瞬杀") {
            ++instant_kill_pets;
        }
    }
    if (instant_kill_pets > 6) {
        instant_kill_pets = 6;
    }
    add_curse_stacks_slot(ctx, owner, zha_slot, instant_kill_pets);

     
     
    ctx->set_hp_zero_conversion(owner, true);

     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_VANISH, owner, ctx->roundCount,  0,
         false,
        [owner, zha_slot](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.slot != zha_slot) {
                return;
            }
            wctx->set_hp_zero_conversion(owner, false);
        },
        WatcherScope::TEAM);

     
    ctx->event_center_.register_watcher(
        EventType::EVENT_HP_TO_ZERO, owner, ctx->roundCount,  0,
         false,
        [owner, zha_slot](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx) {
                return;
            }
             
             
             
            if (wctx->is_vanished(owner, zha_slot)
                || wctx->seerRobot[owner].elfPets[zha_slot].soulMark.id != kZhaMarkId) {
                return;
            }
            if (ev.blocked) {
                 
                if (ev.target == owner) {
                    add_curse_stacks_slot(wctx, owner, zha_slot, 1);
                }
                return;
            }
             
            if (ev.actor != owner || ev.target != 1 - owner || ev.slot != wctx->on_stage[ev.target]
                || wctx->on_stage[owner] != zha_slot || wctx->getPet(owner).hp <= 0
                || wctx->last_landed_hit[ev.target][ev.slot].actor_slot != zha_slot
                || get_curse_stacks_slot(wctx, owner, zha_slot) <= 0) return;
            auto& foes = wctx->seerRobot[ev.target].elfPets;
            unsigned targets = 0;
            for (int slot = 0; slot < 6; ++slot) {
                if (slot != ev.slot && foes[slot].hp == ev.amount) targets |= 1u << slot;
            }
            auto& stash = wctx->getPet(owner).on_stage_storage;
            for (int slot = 0; slot < 6; ++slot) {
                if (!(targets & (1u << slot))) continue;
                if (g_core->force_hp_to_zero_at(wctx, ev.target, slot, owner) == HpZeroResult::EXECUTED
                    && foes[slot].hp <= 0) {
                    stash[kChainKills] = any_int_or(stash[kChainKills]) + 1;
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
constexpr int kZhaStatBoostKey = kZhaMarkId * 100 + 92;    
constexpr int kZhaShieldSourceId = kZhaMarkId * 100 + 95;  
constexpr int kZhaStatBoostValue = 35;
EffectResult soulmark_2378_defeat_bonus(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int subject_slot = resolve_subject_slot_from_args(args);
    if (owner < 0 || owner > 1 || subject_slot < 0) {
        return EffectResult::kOk;
    }
    if (ctx->is_vanished(owner, subject_slot)) {
        return EffectResult::kOk;    
    }
    ElfPet& subject = ctx->seerRobot[owner].elfPets[subject_slot];
    auto& stash = subject.on_stage_storage;
    int count = 0;
    if (auto it = stash.find(kChainKills); it != stash.end()) {
        count = any_int_or(it->second);
        stash.erase(it);
    }
    const int foe = find_defeated_foe_slot(ctx, owner);
    if (foe >= 0 && ctx->last_landed_hit[1 - owner][foe].actor_slot == subject_slot) ++count;
    if (!count || subject.hp <= 0 || ctx->on_stage[owner] != subject_slot) return EffectResult::kOk;
    add_curse_stacks_slot(ctx, owner, subject_slot, 2 * count);
     
     
    auto& kills = subject.soulmark_storage[kZhaStatBoostKey];
    kills = any_int_or(kills) + count;
     
    subject.numericalBase[NumericalPropertyIndex::HP] += kZhaStatBoostValue * count;
    for (auto attr : {NumericalPropertyIndex::PHYSICAL_ATTACK, NumericalPropertyIndex::SPECIAL_ATTACK,
                      NumericalPropertyIndex::DEFENSE, NumericalPropertyIndex::SPECIAL_DEFENSE,
                      NumericalPropertyIndex::SPEED}) {
        subject.numericalBase[attr] += kZhaStatBoostValue * count;
        subject.numericalProperties[attr] += kZhaStatBoostValue * count;
        ctx->ws.battle_attrs[owner][attr] += kZhaStatBoostValue * count;
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
void zha_register_defeated_max_hp_cut(BattleContext* ctx, int owner, int zha_slot) {
    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
         false,
        [owner, zha_slot](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.slot != zha_slot) {
                return;    
            }
            if (wctx->is_vanished(owner, ev.slot)) {
                return;
            }
            if (!g_core || !g_core->reduce_max_hp_pct) {
                return;
            }
            const int opp = 1 - owner;
            (void)g_core->reduce_max_hp_pct(wctx, opp, wctx->on_stage[opp], 35, 1);
        },
        WatcherScope::TEAM);
}

 
 
EffectResult zha_before_hit(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (ctx->on_stage[owner] != resolve_subject_slot_from_args(args)) return EffectResult::kOk;
    ElfPet& me = ctx->getPet(owner);
    if (me.hp <= 0 || me.soulMark.id != kZhaMarkId) return EffectResult::kOk;
    const int max_hp = me.numericalBase[NumericalPropertyIndex::HP];
    const int opp = 1 - owner;
    if (max_hp > 0 && me.hp >= max_hp) {
         
        if (g_core && g_core->break_round_effects) {
            (void)g_core->break_round_effects(ctx, opp);
        }
        if (g_core && g_core->clear_stat_boosts) {
            (void)g_core->clear_stat_boosts(ctx, opp);
        }
        return EffectResult::kOk;
    }
     
     
     
    const int grant = (max_hp - me.hp) / 2;
    if (grant > 0) {
        me.shield_bank_.add(ShieldBank::kSoulShieldPriority, grant, kZhaShieldSourceId,
                             0);
        me.hood_bank_.add(ShieldBank::kSoulShieldPriority, grant, kZhaShieldSourceId,
                           0);
    }
    me.on_stage_storage[kHealRound] = ctx->roundCount;
    return EffectResult::kOk;
}

 
EffectResult soulmark_2378_opp_skill_round_end(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    auto& me = ctx->getPet(owner);
    auto it = me.on_stage_storage.find(kHealRound);
    if (it == me.on_stage_storage.end() || any_int_or(it->second) != ctx->roundCount || me.hp <= 0)
        return EffectResult::kOk;
    me.on_stage_storage.erase(it);
    const int total = me.shield_bank_.total() + me.hood_bank_.total();
    if (total > 0 && g_core && g_core->heal_amount) {
        (void)g_core->heal_amount(ctx, owner, total);
    }
    return EffectResult::kOk;
}

 

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kLiumengMarkId = 2386;

struct LiumengHopeState {
    int danger = 1;           
    int flower = 1;           
    bool matured = false;     
    int kill_watcher_id = -1;
};

EffectResult soulmark_2386_arm_liumeng(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int lm_slot = ctx->find_pet_with_soulmark(owner, kLiumengMarkId);
    if (lm_slot < 0) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->seerRobot[owner].elfPets[lm_slot].soulmark_storage;
    constexpr int kSlotKey = kLiumengMarkId * 100 + 91;
    if (storage.count(kSlotKey)) {
        return EffectResult::kOk;    
    }

     
    const int enemy = 1 - owner;
    int danger = 1;
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx->seerRobot[enemy].elfPets[slot];
        const CommonTrait& trait = pet.commonTrait;
        const bool trait_kill = trait.effect_id == 32 || trait.effect_id == 151
                             || trait.name == "瞬杀";
        const bool soul_kill = pet.soulMark.id != kLiumengMarkId
                            && (pet.soulMark.description.find("秒杀") != std::string::npos
                                || pet.soulMark.description.find("瞬杀") != std::string::npos);
        danger += int(trait_kill) + int(soul_kill);
    }
    LiumengHopeState hs;
    hs.danger = danger;
    storage[hope17::danger] = danger;

     
     
    hs.kill_watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_HP_TO_ZERO, owner, ctx->roundCount,  0,
         false,
        [owner, lm_slot, kSlotKey](BattleContext* wctx, const BattleEvent& ev) {
            if (!wctx || ev.target != owner || ev.blocked) {
                return;
            }
             
            if (wctx->seerRobot[owner].elfPets[lm_slot].soulMark.id != kLiumengMarkId) {
                return;
            }
            auto& st = wctx->seerRobot[owner].elfPets[lm_slot].soulmark_storage;
            auto it = st.find(kSlotKey);
            if (it == st.end()) {
                return;
            }
            const auto h = std::any_cast<LiumengHopeState>(it->second);
            if (h.matured) {
                return;    
            }
            wctx->event_center_.remove_watcher(h.kill_watcher_id);
            st.erase(it);
             
            if (g_core && g_core->pp_reduce) {
                g_core->pp_reduce(wctx, 1 - owner, 9999);
            }
        },
        WatcherScope::TEAM);

    storage[kSlotKey] = hs;
    ensure_curse_wiring(ctx, g_core);    
    return EffectResult::kOk;
}

 
EffectResult soulmark_2386_grow_liumeng(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    int lm_slot = -1;
    for (int i = 0; i < 6; ++i) {
        if (ctx->seerRobot[owner].elfPets[i].soulMark.id == kLiumengMarkId) {
            lm_slot = i;
            break;
        }
    }
    if (lm_slot < 0) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->seerRobot[owner].elfPets[lm_slot].soulmark_storage;
    constexpr int kSlotKey = kLiumengMarkId * 100 + 91;
    auto it = storage.find(kSlotKey);
    if (it == storage.end()) {
        return EffectResult::kOk;    
    }
    LiumengHopeState& hs = std::any_cast<LiumengHopeState&>(it->second);
    if (hs.matured) {
        return EffectResult::kOk;
    }
    hs.flower += 2 * any_int_or(storage[hope17::danger]);
    if (hs.flower >= 100) {
        hs.flower = 100;
        hs.matured = true;
        storage[hope17::matured] = 1;    
        hope17::mature(ctx, owner, lm_slot);
         
        ctx->event_center_.remove_watcher(hs.kill_watcher_id);
        hs.kill_watcher_id = -1;
        ctx->grant_immunity(owner, ImmunityType::INSTANT_KILL,  ~0ULL,
                            0,  0,
                            kLiumengMarkId,  false,
                           EffectScope::TEAM);
    }
    return EffectResult::kOk;
}

 
     
     
     
     
     
     
    SOUL_PROGRAM(kZhaMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2378_arm_zhaxikes,
                          false,  false, SoulScope::ROSTER),
         SoulMarkNodeRef(State::BATTLE_OPPONENT_DEFEAT_STATUS, &soulmark_2378_defeat_bonus,
                          false,  false, SoulScope::STAGE),
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_2378_opp_skill_round_end,
                          false,  false, SoulScope::STAGE)});
     
     
    SOUL_PROGRAM(kLiumengMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2386_arm_liumeng,
                          false,  false, SoulScope::ROSTER),
         SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &hope17::enter, false, true, SoulScope::STAGE, true),
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &hope17::after, false, false, SoulScope::STAGE, true),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &hope17::begin, false, false, SoulScope::STAGE, true),
         SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &hope17::priority, false, false, SoulScope::STAGE, true),
         SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2, &soulmark_2386_grow_liumeng,
                          false,  false, SoulScope::ROSTER)});

}   
