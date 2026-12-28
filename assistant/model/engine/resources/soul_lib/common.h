#ifndef SOUL_LIB_COMMON_H
#define SOUL_LIB_COMMON_H

 
 
 
 
 
 
 
 

#include <effects/effect.h>
#include <effects/event_center.h>
#include <effects/trait_state.h>
#include <fsm/battleContext.h>
#include <plugin/plugin_interface.h>
#include <plugin/core_api.h>
#include <plugin/soul_node_args.h>    
#include <abnormal-system/abnormal-types.h>

#include <algorithm>
#include <cstdlib>
#include <vector>
#include <any>

 
 
 
 
 
inline int any_int_or(const std::any& a, int fallback = 0) {
    if (const int* p = std::any_cast<int>(&a)) {
        return *p;
    }
    return fallback;
}


 
inline const CoreApi* g_core = nullptr;

inline const CoreApi& soul_chance_core() {
    if (!g_core) throw std::logic_error("soul chance requires the core API");
    return *g_core;
}

inline bool roll_soul_gate(BattleContext& ctx, int rule, int subsite, int actor, int target,
                           int pass, int total, ChanceSingleton singleton = ChanceSingleton::ConsumeDraw) {
    return soul_chance_core().roll_legacy_gate(&ctx, pass, total,
        chance_site(ChanceSiteKind::SoulMark, rule, subsite, actor, target), singleton);
}

inline int choose_soul_range(BattleContext& ctx, int rule, int subsite, int actor, int target,
                             int low, int high, ChanceSingleton singleton = ChanceSingleton::ConsumeDraw) {
    return soul_chance_core().choose_legacy_range(&ctx, low, high,
        chance_site(ChanceSiteKind::SoulMark, rule, subsite, actor, target), singleton);
}

inline int choose_soul_slot(BattleContext& ctx, int rule, int subsite, int actor, int target,
                            std::span<const ChanceOption> options,
                            ChanceSingleton singleton = ChanceSingleton::ConsumeDraw) {
    return soul_chance_core().choose_legacy_slot(&ctx, options,
        chance_site(ChanceSiteKind::SoulMark, rule, subsite, actor, target), singleton);
}

 

 
 
 
constexpr const char* kMarkNameEternalTear = "蚀砚之泪";
constexpr int kEternalTearSealThreshold = 4;

inline bool roll_soul_percent(BattleContext& ctx, int mark_id, int subsite_id,
                              int actor, int target, int percent) {
    return soul_chance_core().roll_native_percent(&ctx, ChanceSiteKind::SoulMark, mark_id, subsite_id,
                                           actor, target, percent);
}

inline int resolve_owner_from_args(BattleContext* ctx, const EffectArgs& args) {
    if (args.int_args && args.int_count >= 1) {
        const int owner = args.int_args[0];
        if (owner == 0 || owner == 1) {
            return owner;
        }
    }
    if (ctx && ctx->resolvedDamage.defenderId >= 0 && ctx->resolvedDamage.defenderId <= 1) {
        return ctx->resolvedDamage.defenderId;
    }
    return 0;
}

inline int resolve_target_from_args(BattleContext* ctx, const EffectArgs& args, int owner) {
    if (args.int_args && args.int_count >= 2) {
        const int target = args.int_args[1];
        if (target == 0 || target == 1) {
            return target;
        }
    }
    if (ctx && ctx->resolvedDamage.attackerId >= 0 && ctx->resolvedDamage.attackerId <= 1) {
        return ctx->resolvedDamage.attackerId;
    }
    return 1 - owner;
}

inline int resolve_pet_max_hp(const ElfPet& pet) {
    int max_hp = pet.numericalBase[NumericalPropertyIndex::HP];
    if (max_hp <= 0) {
        max_hp = pet.numericalProperties[NumericalPropertyIndex::HP];
    }
    if (max_hp <= 0) {
        max_hp = pet.hp;
    }
    return max_hp;
}

inline Mark* find_mark(ElfPet& pet, const std::string& name) {
    auto it = std::find_if(
        pet.marks.begin(),
        pet.marks.end(),
        [&](const Mark& mark) { return mark.name == name; }
    );
    if (it == pet.marks.end()) {
        return nullptr;
    }
    return &(*it);
}

inline const Mark* find_mark(const ElfPet& pet, const std::string& name) {
    auto it = std::find_if(
        pet.marks.begin(),
        pet.marks.end(),
        [&](const Mark& mark) { return mark.name == name; }
    );
    if (it == pet.marks.end()) {
        return nullptr;
    }
    return &(*it);
}

inline int get_mark_count(const ElfPet& pet, const std::string& name) {
    const Mark* mark = find_mark(pet, name);
    return mark ? mark->count : 0;
}

inline void add_mark_stacks(ElfPet& pet, const std::string& name, int stacks) {
    if (stacks <= 0) {
        return;
    }

    Mark* mark = find_mark(pet, name);
    if (!mark) {
        pet.marks.emplace_back(0, name);
        mark = &pet.marks.back();
    }
    mark->count += stacks;
}

inline void remove_mark(ElfPet& pet, const std::string& name) {
    std::erase_if(
        pet.marks,
        [&](const Mark& mark) { return mark.name == name; }
    );
}

 
 
 
 
inline int damage_guard_suppress_bits() {
    return (1 << static_cast<int>(DamageEffectCategory::BLOCK))
         | (1 << static_cast<int>(DamageEffectCategory::DETECT));
}

 
 
inline void sync_eternal_tear_suppress_mask(ElfPet& pet) {
    const int bits = damage_guard_suppress_bits();
    if (get_mark_count(pet, kMarkNameEternalTear) >= kEternalTearSealThreshold) {
        pet.damage_suppress_mask |= bits;
    } else {
        pet.damage_suppress_mask &= ~bits;
    }
}

inline bool damage_guard_suppressed(BattleContext* ctx, int defender_id) {
    if (!ctx || defender_id < 0 || defender_id > 1) {
        return true;   
    }
    const ElfPet& defender = ctx->seerRobot[defender_id].elfPets[ctx->on_stage[defender_id]];
    return (defender.damage_suppress_mask & damage_guard_suppress_bits()) != 0;
}

inline bool try_block_current_red_damage(BattleContext* ctx, int defender_id) {
    if (!ctx || defender_id < 0 || defender_id > 1) {
        return false;
    }

    DamageSnapshot& damage = ctx->resolvedDamage;
    if (damage.defenderId != defender_id) {
        return false;
    }
    if (!damage.isRed || damage.final <= 0) {
        return false;
    }
    if (damage_guard_suppressed(ctx, defender_id)) {
        return false;
    }

    damage.base = 0;
    damage.afterAdd = 0;
    damage.afterMul = 0;
    damage.final = 0;
    damage.addPct = 0;
    damage.mulCoef = 0.0;
    return true;
}

inline void reflect_damage_to_attacker(BattleContext* ctx, int attacker_id, int amount) {
    if (!ctx || attacker_id < 0 || attacker_id > 1 || amount <= 0) {
        return;
    }

    ElfPet& attacker = ctx->seerRobot[attacker_id].elfPets[ctx->on_stage[attacker_id]];
    attacker.hp -= amount;
    if (attacker.hp < 0) {
        attacker.hp = 0;
    }
}

inline void clear_mark_from_all_pets(SeerRobot& robot, const std::string& name) {
    for (ElfPet& pet : robot.elfPets) {
        remove_mark(pet, name);
        if (name == kMarkNameEternalTear) {
            sync_eternal_tear_suppress_mask(pet);   
        }
    }
}

 

inline bool onstage_has_soul_mark(BattleContext* ctx, int owner, int mark_id) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    const ElfPet& pet = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    return pet.soulMark.id == mark_id;
}


 
inline uint64_t attack_damage_coverage() {
    return coverage_union({State::BATTLE_FIRST_ATTACK_DAMAGE,
                           State::BATTLE_SECOND_ATTACK_DAMAGE});
}

 
 
 
 
 
 
 
 
inline bool is_defeat_timing_state(State s) {
    return s == State::BATTLE_OPPONENT_DEFEAT_STATUS
        || s == State::BATTLE_AFTER_DEFEATING_OPPONENT;
}

 
 
 
inline int resolve_subject_slot_from_args(const EffectArgs& args) {
    if (args.int_args && args.int_count >= 3) {
        const int slot = args.int_args[2];
        if (slot >= 0 && slot <= 5) {
            return slot;
        }
    }
    return -1;
}

 
 
 
 
 
 
inline int find_defeated_foe_slot(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return -1;
    }
    const int foe = 1 - owner;
    const int foe_slot = ctx->on_stage[foe];
    if (ctx->seerRobot[foe].elfPets[foe_slot].hp > 0) {
        return -1;   
    }
    if (ctx->last_damage_actor[foe][foe_slot] != owner) {
        return -1;   
    }
    return foe_slot;
}

 
 
 
 

#endif  
