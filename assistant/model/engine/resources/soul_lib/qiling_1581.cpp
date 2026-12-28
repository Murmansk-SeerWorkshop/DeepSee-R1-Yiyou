 
 
 
 
 
 
 
 
 
#include "common.h"
#include "../qiling_runtime.h"

namespace {

constexpr int kShenyinMaxStacks = 3;

struct ShenyinStorage {
    int stacks = 0;   
     
     
     
    bool damage_pending = false;
    int entered_round = 0;    
};

 
constexpr int kShieldSourceShenzhao = 158101;   
constexpr int kShieldSourceShenqi = 158102;     
constexpr int kShenqiShieldPct = 30;            
                                                

 
static int shenyin_denom(int stacks) {
    if (stacks >= 3) return 4;
    if (stacks >= 2) return 6;
    return 8;
}

EffectResult soulmark_1581_deploy(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    const int holder = ctx->find_mark_in_roster(owner, 1581);
    if (holder >= 0) {
        const int max_hp = resolve_pet_max_hp(ctx->seerRobot[owner].elfPets[holder]);
        if (max_hp > 0) {
            ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority,
                max_hp * kShenqiShieldPct / 100, kShieldSourceShenzhao,  0);
        }
    }
    const int opponent = 1 - owner;
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SWAP,
        owner,
        ctx->roundCount,
         0,   
         false,
        [opponent, owner](BattleContext* wctx, const BattleEvent& event) {
            if (event.actor != opponent) {
                return;   
            }
             
             
             
            const int holder_slot = wctx->find_mark_in_roster(owner, 1581);
             
             
             
             
             
             
            ElfPet& actor_pet = wctx->getPet(event.actor);
            auto& storage = actor_pet.soulmark_storage;
            int stacks = 0;
            if (const auto existing = storage.find(1581); existing != storage.end()) {
                stacks = std::any_cast<ShenyinStorage&>(existing->second).stacks;
            }
            if (holder_slot < 0) {
                 
                 
                 
                qiling::publish_shenyin_stacks(wctx->plugin_storage, opponent, stacks);
                return;
            }
            if (!storage.count(1581)) {
                storage[1581] = ShenyinStorage{};
            }
            ShenyinStorage& slot = std::any_cast<ShenyinStorage&>(storage[1581]);
            slot.stacks = std::min(kShenyinMaxStacks, slot.stacks + 1);
            slot.damage_pending = true;
            slot.entered_round = wctx->roundCount;
             
             
             
            qiling::publish_shenyin_stacks(wctx->plugin_storage, opponent, slot.stacks);
        },
        WatcherScope::TEAM   
    );
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult soulmark_1581_phase_end_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int holder = ctx->find_mark_in_roster(owner, 1581);
    if (holder < 0) {
        return EffectResult::kOk;    
    }
    const int basis = resolve_pet_max_hp(ctx->seerRobot[owner].elfPets[holder]);
    if (basis <= 0) {
        return EffectResult::kOk;
    }
    const int target_side = 1 - owner;
    auto& pets = ctx->seerRobot[target_side].elfPets;
    for (int slot = 0; slot < 6; ++slot) {
        auto it = pets[slot].soulmark_storage.find(1581);
        if (it == pets[slot].soulmark_storage.end()) {
            continue;
        }
        ShenyinStorage& st = std::any_cast<ShenyinStorage&>(it->second);
        if (!st.damage_pending) {
            continue;
        }
        st.damage_pending = false;    
        if (slot != ctx->on_stage[target_side] || st.entered_round != ctx->roundCount) {
            continue;    
        }
         
        if (g_core && g_core->deal_true_damage) {
            g_core->deal_true_damage(ctx, target_side,
                                     std::max(1, basis / shenyin_denom(st.stacks)), owner);
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult soulmark_1581_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int holder = ctx->find_mark_in_roster(owner, 1581);
     
    const bool active = holder >= 0 && ctx->on_stage[owner] == holder
                        && ctx->seerRobot[owner].elfPets[holder].hp > 0;

     
     
     
    {
        const int foe = 1 - owner;
        auto& pets = ctx->seerRobot[foe].elfPets;
         
         
        const int extra = ctx->count_extra_spirits(foe, ExtraSpiritState::ALIVE);
        int alive = extra;
        for (int slot = 0; slot < 6; ++slot) {
            pets[slot].is_locked = false;    
            if (pets[slot].hp > 0) {
                ++alive;
            }
        }
        int mask = 0;
        const int cap = alive - 2;    
        if (active && cap >= 1) {
            const int low = 1;
            const int high = alive >= 5 ? 3 : 2;
            const int upper = high < cap ? high : cap;
            int n = choose_soul_range(*ctx, 1581, 0, owner, foe, low, upper);
             
            std::vector<ChanceOption> candidates;
            candidates.reserve(alive - 1);
            for (int slot = 0; slot < 6; ++slot) {
                if (slot != ctx->on_stage[foe] && pets[slot].hp > 0) {
                    candidates.push_back({slot, 1});
                }
            }
            for (int i = 0; i < extra; ++i) {
                candidates.push_back({6 + i, 1});
            }
            while (n > 0 && !candidates.empty()) {
                const int slot = choose_soul_slot(*ctx, 1581, 1, owner, foe, candidates);
                if (slot < 6) {
                    pets[slot].is_locked = true;
                    mask |= (1 << slot);
                }
                auto chosen = std::find_if(candidates.begin(), candidates.end(),
                    [slot](const ChanceOption& option) { return option.id == slot; });
                *chosen = candidates.back();
                candidates.pop_back();
                --n;
            }
        }
        qiling::publish_exile_mask(ctx->plugin_storage, foe, mask);
    }

     
    if (active) {
        ElfPet& self = ctx->seerRobot[owner].elfPets[holder];
        const int max_hp = resolve_pet_max_hp(self);
        if (max_hp > 0) {
            if (self.hp * 2 > max_hp) {    
                 
                 
                ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                                     0,  1,
                                     15813,  false,
                                    EffectScope::TEAM,
                                     0,  -1,
                                    ImmunityTier::Modern,
                                    [owner, holder](const BattleContext* c, int) {
                                        return c && c->on_stage[owner] == holder;
                                    });
                ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),
                                     0,  1,
                                     15814,  false,
                                    EffectScope::TEAM,
                                     0,  -1,
                                    ImmunityTier::Modern,
                                    [owner, holder](const BattleContext* c, int) {
                                        return c && c->on_stage[owner] == holder;
                                    });
            } else if (self.hp * 2 < max_hp && g_core) {    
                self.shield_bank_.add(ShieldBank::kSoulShieldPriority,
                                      max_hp * kShenqiShieldPct / 100,
                                      kShieldSourceShenqi,  0);
            }
        }
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 

 
     
     
     
     
     
     
     
     
     
     
     
     
     
    SOUL_PROGRAM(1581, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_1581_deploy,
                          true,  false, SoulScope::ROSTER),
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_1581_phase_end_damage,
                          false,  false, SoulScope::ROSTER),
          
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_1581_round_start,
                          false,  false, SoulScope::ROSTER)});

}   
