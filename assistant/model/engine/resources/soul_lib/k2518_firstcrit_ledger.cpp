 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

constexpr int kMarkId = 2518;
constexpr int kEpochSlot = kMarkId * 100 + 9;       
constexpr int kCritTicketSlot = kMarkId * 100 + 8;  
constexpr int kPreemptFlagBase = 990381500;         

struct Runtime {
    int epoch = -1;
    bool first_crit_done = false;
    int my_crits = 0;
    int opp_crits = 0;
};

Runtime& runtime_of(BattleContext* ctx, int owner) {
    auto& storage = ctx->getPet(owner).soulmark_storage;
    if (!storage.count(kMarkId)) {
        storage[kMarkId] = Runtime{};
    }
    return std::any_cast<Runtime&>(storage[kMarkId]);
}

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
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
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
EffectResult k2518_enter(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ElfPet& pet = ctx->getPet(owner);
     
    Runtime& rt = runtime_of(ctx, owner);
    if (rt.epoch != ctx->pipeline_valid_id[owner]) {
        rt = Runtime{};
        rt.epoch = ctx->pipeline_valid_id[owner];
    }
     
    auto it = pet.soulmark_storage.find(kCritTicketSlot);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(kCritTicketSlot, int{-1}).first;
    }
    if (int* epoch = std::any_cast<int>(&it->second)) {
        if (*epoch == ctx->pipeline_valid_id[owner]) {
            return EffectResult::kOk;
        }
        *epoch = ctx->pipeline_valid_id[owner];
    }
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (bucket_owner != owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, owner, kMarkId)) {
                return;
            }
            Runtime& rt = runtime_of(c, owner);
            if (rt.epoch != c->pipeline_valid_id[owner]) {
                return;    
            }
            if (d.attackerId == owner && d.isCrit) {
                rt.my_crits++;
                rt.first_crit_done = true;    
            } else if (d.attackerId == 1 - owner && d.isCrit) {
                rt.opp_crits++;
            }
        });
    return EffectResult::kOk;
}

 
EffectResult k2518_fmr_must_crit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    Runtime& rt = runtime_of(ctx, owner);
    if (rt.first_crit_done) {
        return EffectResult::kOk;    
    }
    ctx->ws.must_crit[owner] = true;    
    return EffectResult::kOk;
}

 
EffectResult k2518_round_end_purge(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    Runtime& rt = runtime_of(ctx, owner);
    if (rt.first_crit_done) {
        return EffectResult::kOk;    
    }
    if (!g_core->clear_stat_boosts || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int cleared = g_core->clear_stat_boosts(ctx, 1 - owner);
    if (cleared > 0) {
        (void)g_core->break_round_effects(ctx, 1 - owner);    
    }
    return EffectResult::kOk;
}

 
EffectResult k2518_round_end_settle(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    Runtime& rt = runtime_of(ctx, owner);
    if (rt.my_crits > rt.opp_crits) {
         
        if (!g_core->apply_anomaly) {
            return EffectResult::kOk;
        }
        const HostRow row = ctx ? host_row(ctx, a, kMarkId) : HostRow{};
         
         
         
         
         
         
         
        const int burn_rounds = db_at(row, 1, 0) + 2;
        (void)g_core->apply_anomaly(ctx, 1 - owner,
                                    static_cast<int>(AbnormalStatusId::Incinerate),
                                    burn_rounds, owner);
    } else if (rt.my_crits < rt.opp_crits) {
         
        if (!g_core->heal_amount || ctx->getPet(owner).hp <= 0) {
            return EffectResult::kOk;
        }
        const int max_self = resolve_pet_max_hp(ctx->getPet(owner));
        const int max_opp = resolve_pet_max_hp(ctx->getPet(1 - owner));
        const int diff = max_self > max_opp ? max_self - max_opp
                                            : max_opp - max_self;
        if (diff > 0) {
            (void)g_core->heal_amount(ctx, owner, diff);
        }
    } else {
         
        ctx->plugin_storage[kPreemptFlagBase + owner] = 1;
    }
    return EffectResult::kOk;
}

 
EffectResult k2518_fmr_preempt(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, kMarkId)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kPreemptFlagBase + owner);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage.erase(it);
    const HostRow row = host_row(ctx, a, kMarkId);
    const int tier = db_at(row, 1, 0);
    ctx->ws.preemptive_level[owner] += (tier == 0 ? 1 : 3);    
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(kMarkId, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k2518_enter,
                              false,  true, SoulScope::STAGE,
                              false),
                       SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT,
                             &k2518_fmr_must_crit,
                              false,  false, SoulScope::STAGE,
                              false),
                       SOUL_NODE(State::BATTLE_ROUND_END, &k2518_round_end_purge,
                              false,  false, SoulScope::STAGE,
                              false),
                       SOUL_NODE(State::BATTLE_ROUND_END, &k2518_round_end_settle,
                              false,  false, SoulScope::STAGE,
                              true),
                       SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT,
                             &k2518_fmr_preempt,
                              false,  false, SoulScope::STAGE,
                              true)});
