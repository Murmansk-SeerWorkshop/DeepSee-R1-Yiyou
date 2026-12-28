 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
 
constexpr int kJiyuanMarkId = 2414;
constexpr int kDispelChanceSite = 0;
constexpr int kRestorePpChanceSite = 1;
constexpr int kReducePpChanceSite = 2;
constexpr int kStatBoostChanceSite = 3;
constexpr int kHealAndDamageChanceSite = 4;
constexpr int kSuanliPerEntry = 100;    
constexpr int kTurbulenceCost = 50;     
constexpr int kNoRollBonus = 20;        
constexpr int kFiveRollPct = 20;        
constexpr int kHealAmount = 200;        

constexpr int kSuanliKey = kJiyuanMarkId * 100 + 1;
constexpr int kRestrictedKey = kJiyuanMarkId * 100 + 2;
constexpr int kTurbulenceKey = kJiyuanMarkId * 100 + 3;
constexpr int kResonanceDoneKey = kJiyuanMarkId * 100 + 4;
constexpr int kBoostedCopies = kJiyuanMarkId * 100 + 5;
constexpr int kResPendingFlag = 46904100;    
constexpr int kResPendingSlot = 46904110;
constexpr int kResPendingBonus = 46904120;
constexpr int kRestoreWatcherFlag = 46904130;

int pub_int(const BattleContext* ctx, int key) {
    auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

bool is_lock_trait(TraitKind k) {
    return k == TraitKind::InstantKill || k == TraitKind::Tenacious
        || k == TraitKind::Revival;
}

void clear_restriction_suppression(BattleContext* ctx, int owner) {
    auto& v = ctx->trait_state_[owner].suppressions;
    v.erase(std::remove_if(v.begin(), v.end(),
                           [owner](const TraitSuppression& s) {
                               return s.source_owner == owner && is_lock_trait(s.kind);
                           }),
            v.end());
}

void apply_restriction_suppression(BattleContext* ctx, int owner) {
    clear_restriction_suppression(ctx, owner);    
    const int slot = ctx->on_stage[owner];
    for (TraitKind k : {TraitKind::InstantKill, TraitKind::Tenacious, TraitKind::Revival}) {
        ctx->trait_state_[owner].suppressions.push_back(TraitSuppression{k, owner, slot, 0});
    }
}

void restore_pending_temp_max(BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1 || pub_int(ctx, kResPendingFlag + side) == 0) {
        return;
    }
    const int slot = pub_int(ctx, kResPendingSlot + side);
    const int bonus = pub_int(ctx, kResPendingBonus + side);
    if (slot >= 0 && slot < 6 && bonus > 0 && !ctx->is_vanished(side, slot)) {
        ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
        int& cap = pet.numericalBase[NumericalPropertyIndex::HP];
        cap = std::max(1, cap - bonus);
        pet.hp = std::min(pet.hp, cap);
    }
    ctx->plugin_storage[kResPendingFlag + side] = 0;
}

void trigger_resonance(BattleContext* ctx, int owner, ElfPet* self, int slot) {
    if (!ctx || !self) {
        return;
    }
    if (any_int_or(self->on_stage_storage[kResonanceDoneKey]) != 0) {
        return;
    }
    self->on_stage_storage[kResonanceDoneKey] = 1;
    self->on_stage_storage[kRestrictedKey] = false;
    clear_restriction_suppression(ctx, owner);
    if (pub_int(ctx, kResPendingFlag + owner) == 0) {
        const int orig = self->numericalBase[NumericalPropertyIndex::HP];
        int after = orig;
        if (g_core && g_core->raise_max_hp_pct) {
            after = g_core->raise_max_hp_pct(ctx, owner, slot, 10);
        }
        if (after > orig) {
            ctx->plugin_storage[kResPendingFlag + owner] = 1;
            ctx->plugin_storage[kResPendingSlot + owner] = slot;
            ctx->plugin_storage[kResPendingBonus + owner] = after - orig;
        }
    }
}

 
bool turbulence_boost_eligible(const EffectiveTrait& t) {
    if (t.kind == TraitKind::None || t.kind == TraitKind::VoidDodge) {
        return false;
    }
    return trait_proc_permille(t) <= 200;
}

 
ElfPet* jiyuan_pet(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return nullptr;
    }
    const int slot = ctx->find_pet_with_soulmark(owner, kJiyuanMarkId);
    if (slot < 0 || slot != ctx->on_stage[owner]) {
        return nullptr;
    }
    ElfPet& pet = ctx->seerRobot[owner].elfPets[slot];
    if (pet.hp <= 0) {
        return nullptr;
    }
    return &pet;
}

int suanli_of(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kSuanliKey);
    return it == pet.on_stage_storage.end() ? 0 : any_int_or(it->second);
}

bool turbulence_of(const ElfPet& pet) {
    auto it = pet.on_stage_storage.find(kTurbulenceKey);
    return it != pet.on_stage_storage.end()
        && std::any_cast<bool>(&it->second) && *std::any_cast<bool>(&it->second);
}

 
 
bool resonance_active(BattleContext* ctx, int owner) {
    const TraitKind self_kind = ctx->trait_state_[owner].own.kind;
    if (self_kind != TraitKind::InstantKill && self_kind != TraitKind::Tenacious
        && self_kind != TraitKind::Revival) {
        return false;
    }
    const int foe = 1 - owner;
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->is_vanished(foe, slot)) {
            continue;
        }
        const CommonTrait& trait = ctx->seerRobot[foe].elfPets[slot].commonTrait;
        if (trait_kind_from_name(trait.name) == self_kind) {
            return true;
        }
    }
    return false;
}

 
 
EffectResult soulmark_4797_arm_jiyuan(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet* self = jiyuan_pet(ctx, owner);
    if (!self) {
        return EffectResult::kOk;
    }
    restore_pending_temp_max(ctx, owner);    
    self->on_stage_storage[kSuanliKey] = kSuanliPerEntry;
    self->on_stage_storage[kTurbulenceKey] = false;
    self->on_stage_storage[kResonanceDoneKey] = 0;
    self->on_stage_storage[kRestrictedKey] = true;
    apply_restriction_suppression(ctx, owner);
    if (pub_int(ctx, kRestoreWatcherFlag + owner) == 0) {
        ctx->plugin_storage[kRestoreWatcherFlag + owner] = 1;
        auto restore_cb = [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner) {
                return;
            }
            restore_pending_temp_max(c, owner);
        };
        ctx->event_center_.register_watcher(
            EventType::EVENT_SWAP, owner, ctx->roundCount, 0, false, restore_cb,
            WatcherScope::TEAM);
        ctx->event_center_.register_watcher(
            EventType::EVENT_ENTER_STAGE, owner, ctx->roundCount, 0, false, restore_cb,
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
 
EffectResult soulmark_4797_round_pay_jiyuan(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet* self = jiyuan_pet(ctx, owner);
    if (!self) {
        return EffectResult::kOk;
    }
    int suanli = suanli_of(*self);
    const bool turbulence = suanli >= kTurbulenceCost;
    if (turbulence) {
        suanli -= kTurbulenceCost;
    }
    self->on_stage_storage[kSuanliKey] = suanli;
    self->on_stage_storage[kTurbulenceKey] = turbulence;
    auto& traits = ctx->trait_state_[owner];
    traits.own.proc_forced = turbulence && turbulence_boost_eligible(traits.own);
     
    std::vector<int> boosted;
    if (turbulence) {
        for (int i = 0; i < static_cast<int>(traits.copies.size()); ++i) {
            auto& t = traits.copies[i].trait;
            if (!t.proc_forced && turbulence_boost_eligible(t)) {
                t.proc_forced = true;
                boosted.push_back(i);
            }
        }
    }
    self->on_stage_storage[kBoostedCopies] = std::move(boosted);
     
    if (turbulence && resonance_active(ctx, owner)) {
        trigger_resonance(ctx, owner, self, ctx->on_stage[owner]);
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_4797_round_end_jiyuan(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    ElfPet* self = jiyuan_pet(ctx, owner);
    if (!self) {
        return EffectResult::kOk;
    }
    const bool turbulence = turbulence_of(*self);
    const auto may = [ctx, owner, turbulence](int subsite, int target) {
        return turbulence || roll_soul_percent(*ctx, kJiyuanMarkId, subsite, owner, target, kFiveRollPct);
    };
    const int foe = 1 - owner;
    int fired = 0;

     
    if (may(kDispelChanceSite, owner)) {
        if (g_core && g_core->dispel_active_anomalies) {
            (void)g_core->dispel_active_anomalies(ctx, owner);
        }
        ++fired;
    }
     
    if (may(kRestorePpChanceSite, owner)) {
        if (g_core && g_core->pp_restore) {
            (void)g_core->pp_restore(ctx, owner, 1,  false);
        }
        ++fired;
    }
     
    if (may(kReducePpChanceSite, foe)) {
        if (g_core && g_core->pp_reduce) {
            (void)g_core->pp_reduce(ctx, foe, 1);
        }
        ++fired;
    }
     
    if (may(kStatBoostChanceSite, owner)) {
        if (g_core && g_core->stat_change) {
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                (void)g_core->stat_change(ctx, owner, i, 1);
            }
        }
        ++fired;
    }
     
     
    if (may(kHealAndDamageChanceSite, foe)) {
        if (g_core && g_core->heal_amount) {
            (void)g_core->heal_amount(ctx, owner, kHealAmount);
        }
        if (g_core && g_core->deal_pink_damage) {
            (void)g_core->deal_pink_damage(ctx, foe, kHealAmount, DamageKind::FIXED, owner);
        }
        ++fired;
    }
     
    if (fired == 0) {
        self->on_stage_storage[kSuanliKey] = suanli_of(*self) + kNoRollBonus;
    }
    self->on_stage_storage[kTurbulenceKey] = false;
    return EffectResult::kOk;
}

 
EffectResult clear_copy_boosts(BattleContext* ctx, const EffectArgs& args) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) return EffectResult::kOk;
    auto& storage = ctx->getPet(owner).on_stage_storage;
    auto it = storage.find(kBoostedCopies);
    if (it == storage.end()) return EffectResult::kOk;
    auto& copies = ctx->trait_state_[owner].copies;
    for (int i : std::any_cast<const std::vector<int>&>(it->second)) {
        if (i < static_cast<int>(copies.size())) copies[i].trait.proc_forced = false;
    }
    storage.erase(it);
    return EffectResult::kOk;
}

 
 
SOUL_PROGRAM(kJiyuanMarkId, {
    SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4797_arm_jiyuan,
                     false,  true),
    SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_4797_round_pay_jiyuan,
                     false,  false),
    SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2, &clear_copy_boosts, false, false),
    SoulMarkNodeRef(State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, &soulmark_4797_round_end_jiyuan,
                     false,  false)});

}   
