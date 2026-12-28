 
 
 
#include "../entry_window.h"
#include "common.h"
#include "../moves_lib/ade_d43d5761_carrier.h"

namespace {

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
constexpr int kMiaoShiMarkId = 2478;
constexpr int kMiaoShiWindow = 3;               
constexpr int kMiaoShiThresholdPct = 54;        
 
 
constexpr int kMiaoShiModeKey = kMiaoShiMarkId * 100 + 7;

struct MiaoShiState {
    int window = 0;         
    int damage_taken = 0;   
    int mode = 0;           
    int watcher_epoch = -1;
};

MiaoShiState& miaoshi_state(BattleContext* ctx, int owner) {
     
    const int key = kMiaoShiMarkId * 100 + owner;
    auto& storage = ctx->plugin_storage;
    auto it = storage.find(key);
    if (it == storage.end()) {
        it = storage.emplace(key, MiaoShiState{}).first;
    }
    return std::any_cast<MiaoShiState&>(it->second);
}

 
int miaoshi_mode_of(BattleContext& ctx, int owner) {
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx.seerRobot[owner].elfPets[slot];
        if (pet.soulMark.id != kMiaoShiMarkId) {
            continue;
        }
        auto it = pet.soulmark_storage.find(kMiaoShiModeKey);
        return it == pet.soulmark_storage.end() ? 0 : any_int_or(it->second);
    }
    return 0;
}

bool miaoshi_is_poison_kind(TraitKind kind) {
    return kind == TraitKind::ActivePoisonPhysical || kind == TraitKind::ActivePoisonSpecial
        || kind == TraitKind::PassivePoison;
}

 
 
 
void miaoshi_refresh_copies(BattleContext* ctx, int owner) {
    const int enemy = 1 - owner;
    auto& copies = ctx->trait_state_[owner].copies;
    copies.erase(std::remove_if(copies.begin(), copies.end(),
                                [enemy](const TraitOverlay& e) {
                                    return e.source_owner == enemy && e.source_slot < 0
                                        && e.source_valid_id == 0;
                                }),
                 copies.end());
    bool seen[64] = {false};    
    for (int slot = 0; slot < 6; ++slot) {
        if (ctx->is_vanished(enemy, slot)) {
            continue;    
                         
        }
        const CommonTrait& src = ctx->seerRobot[enemy].elfPets[slot].commonTrait;
        EffectiveTrait t = effective_trait_from_common(src);
        if (t.kind == TraitKind::None) {
            continue;    
        }
        const int k = static_cast<int>(t.kind);
        if (k >= 0 && k < 64) {
            if (seen[k]) {
                continue;    
            }
            seen[k] = true;
        }
        t.star_level = 5;                      
        t.proc_override_permille = 990;        
        t.any_attack_type = true;              
        t.modern_anomaly_channel = miaoshi_is_poison_kind(t.kind);    
         
         
        ctx->copy_common_trait(owner, t,  enemy,  0,
                                -1);
    }
}

 
EffectResult soulmark_4872_arm_miaoshi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    MiaoShiState& st = miaoshi_state(ctx, owner);
    auto& mem = ctx->getPet(owner).soulmark_storage;
    st.window = kMiaoShiWindow + mem.count(241500) + mem.count(241600);
    st.damage_taken = 0;
    st.mode = 0;
    {
        const int slot = ctx->find_pet_with_soulmark(owner, kMiaoShiMarkId);
        if (slot >= 0) {
            ctx->seerRobot[owner].elfPets[slot].soulmark_storage[kMiaoShiModeKey] = 0;
        }
    }

     
    entry_window::immune(ctx, owner, ImmunityType::ANOMALY, st.window,
                         kMiaoShiMarkId, false, kMiaoShiMarkId * 10 + 1);
    ctx->rule_center_.grant_reflect(owner,  -1,  kMiaoShiMarkId,
                                     owner,  st.window);
     
    entry_window::immune(ctx, owner, ImmunityType::STAT_DROP, st.window,
                         kMiaoShiMarkId, false, kMiaoShiMarkId * 10 + 2);
     
    miaoshi_refresh_copies(ctx, owner);

     
     
    const int kAmpKey = kMiaoShiMarkId * 100 + 91 + owner;
    if (!ctx->plugin_storage.count(kAmpKey)) {
        ctx->plugin_storage.emplace(kAmpKey, true);
        ctx->register_default_damage_effect(
            DamagePhase::AMP, owner, DamageEffectCategory::AMP,
            [owner](BattleContext* c, int bucket_owner) {
                if (!c || bucket_owner != owner) {
                    return;
                }
                if (c->getPet(owner).id != 4872 || miaoshi_mode_of(*c, owner) != 2) {
                    return;    
                }
                DamageSnapshot& damage = c->resolvedDamage;
                if (damage.attackerId != owner || !damage.isRed || damage.final <= 0) {
                    return;
                }
                damage.addPct += 100;    
            });
    }

     
    if (st.watcher_epoch != ctx->watcher_valid_id[owner]) {
        st.watcher_epoch = ctx->watcher_valid_id[owner];
        ctx->event_center_.register_watcher(
            EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.target != owner || ev.amount <= 0) {
                    return;
                }
                MiaoShiState& s = miaoshi_state(c, owner);
                if (s.window > 0) {
                    s.damage_taken += ev.amount;
                }
            }, WatcherScope::ON_STAGE, st.watcher_epoch, kMiaoShiMarkId);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
EffectResult soulmark_4872_round_apply_miaoshi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int mode = miaoshi_mode_of(*ctx, owner);
    if (mode == 2) {
        ctx->ws.must_crit[owner] = true;                            
        ctx->ws.skill_element_grant_valid[owner] = true;            
        ctx->ws.skill_element_grant[owner][0] = 222;
        ctx->ws.skill_element_grant[owner][1] = 0;
    } else if (mode == 1) {
        ctx->ws.skill_element_grant_valid[owner] = true;            
        ctx->ws.skill_element_grant[owner][0] = 12;
        ctx->ws.skill_element_grant[owner][1] = 0;
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult soulmark_4872_move_right_priority_miaoshi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (miaoshi_mode_of(*ctx, owner) != 2) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += 1;    
    return EffectResult::kOk;
}

 
 
 
EffectResult soulmark_4872_after_action_miaoshi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->ws.skill_used[owner] || miaoshi_mode_of(*ctx, owner) != 1) {
        return EffectResult::kOk;    
    }
    const int target = 1 - owner;
    if (ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;
    }
     
    static constexpr ChanceOption kDebuffs[] = {
        {static_cast<int>(AbnormalStatusId::Poison), 1},       
        {static_cast<int>(AbnormalStatusId::Burn), 1},         
        {static_cast<int>(AbnormalStatusId::Frostbite), 1},    
        {static_cast<int>(AbnormalStatusId::Confusion), 1},    
        {static_cast<int>(AbnormalStatusId::Weakness), 1},     
        {static_cast<int>(AbnormalStatusId::Blind), 1},        
        {static_cast<int>(AbnormalStatusId::Bind), 1},         
        {static_cast<int>(AbnormalStatusId::Distraction), 1},  
        {static_cast<int>(AbnormalStatusId::Silence), 1},      
    };
    const int pick = choose_soul_slot(*ctx, kMiaoShiMarkId, 0, owner, target, kDebuffs);
    ApplyAnomalyResult r = ApplyAnomalyResult::INVALID_PARAM;
    if (g_core && g_core->apply_anomaly) {
        r = g_core->apply_anomaly(ctx, target, pick,  2, owner);
    }
    const bool landed = (anomaly_triggered(r));
    if (landed) {
        return EffectResult::kOk;
    }
     
    for (int slot = 0; slot < 6; ++slot) {
        if (slot == ctx->on_stage[owner]) {
            continue;    
        }
        ElfPet& mate = ctx->seerRobot[owner].elfPets[slot];
        if (mate.hp <= 0 || mate.hp >= mate.numericalBase[NumericalPropertyIndex::HP]) {
            continue;
        }
         
        mate.hp = std::min(mate.numericalBase[NumericalPropertyIndex::HP], mate.hp + 99);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_4872_refresh_miaoshi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    MiaoShiState& st = miaoshi_state(ctx, owner);
    if (st.window > 0) {
        miaoshi_refresh_copies(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_4872_settle_miaoshi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    MiaoShiState& st = miaoshi_state(ctx, owner);
    if (st.window <= 0) {
        return EffectResult::kOk;    
    }
    --st.window;
    if (st.window > 0) {
        return EffectResult::kOk;    
    }
     
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = self.numericalBase[NumericalPropertyIndex::HP];
    st.mode = 100LL * st.damage_taken < 1LL * max_hp * kMiaoShiThresholdPct ? 1 : 2;
    bool anger = self.soulmark_storage.count(241500);
    bool mercy = self.soulmark_storage.count(241600);
    if (anger != mercy) st.mode = anger ? 2 : 1;
    std::erase_if(ctx->trait_state_[owner].copies, [owner](const TraitOverlay& e) {
        return e.source_owner == 1-owner && e.source_slot < 0 && e.source_valid_id == 0;
    });
     
     
    const int slot = ctx->find_pet_with_soulmark(owner, kMiaoShiMarkId);
    if (slot >= 0) {
        ctx->seerRobot[owner].elfPets[slot].soulmark_storage[kMiaoShiModeKey] = st.mode;
    }
    return EffectResult::kOk;
}

 
     
     
     
EffectResult reopen(BattleContext* c, const EffectArgs& a) {
    int s = resolve_owner_from_args(c,a);
    if (c->getPet(s).soulmark_storage.erase(241100))
        return soulmark_4872_arm_miaoshi(c,a);
    return EffectResult::kOk;
}
    SOUL_PROGRAM(kMiaoShiMarkId, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE,
                         &soulmark_4872_arm_miaoshi,  false,  false),
         SoulMarkNodeRef(State::BATTLE_FIRST_ACTION_END, &reopen),
         SoulMarkNodeRef(State::BATTLE_SECOND_ACTION_END, &reopen),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_4872_refresh_miaoshi,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_2, &soulmark_4872_settle_miaoshi,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &soulmark_4872_after_action_miaoshi,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &soulmark_4872_after_action_miaoshi,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_4872_round_apply_miaoshi,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_4872_move_right_priority_miaoshi,
                          false,  false)});

}   
