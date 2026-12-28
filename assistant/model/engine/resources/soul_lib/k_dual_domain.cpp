 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "../entry_window.h"
#include "common.h"

#include <algorithm>
#include <vector>

namespace {

constexpr int kTier1780 = 1780;
constexpr int kTier1935 = 1935;

 
 
 
 
 
constexpr int kStorBase1780 = 990178000;
constexpr int kStorBase1935 = 990193500;

constexpr int kSlotCat = 0;
constexpr int kSlotExpiry = 1;
constexpr int kSlotSwap = 2;
constexpr int kSlotHit = 3;
constexpr int kSlotPlRound = 4;
constexpr int kSlotPlAmount = 5;
constexpr int kSlotHealTicket = 6;
constexpr int kSlotWired = 7;

constexpr int kDomainNone = 0;
constexpr int kDomainMachine = 1;
constexpr int kDomainDimension = 2;

constexpr int kDomainRounds = 3;       
constexpr int kDrainDenom = 3;         

int stor_key(int macro, int owner, int slot) {
    return (macro == kTier1935 ? kStorBase1935 : kStorBase1780) + owner * 10 + slot;
}

int stor_get(const BattleContext* ctx, int key) {
    if (!ctx) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    return any_int_or(it->second);
}

bool domain_active(const BattleContext* ctx, int macro, int owner) {
    const int cat = stor_get(ctx, stor_key(macro, owner, kSlotCat));
    if (cat == kDomainNone) {
        return false;
    }
    return ctx->roundCount < stor_get(ctx, stor_key(macro, owner, kSlotExpiry));
}

 
struct HostRow {
    const std::vector<int>* db = nullptr;
    bool valid = false;
};

HostRow host_row(BattleContext* ctx, const SoulNodeArgs& a, int mark_id) {
    HostRow row;
    if (!ctx || a.owner < 0 || a.owner > 1) {
        return row;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(a.owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    row.db = &ctx->seerRobot[a.owner].elfPets[slot].soulMark.args.owned_int_args;
    row.valid = true;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

 
 
int machine_cap_pct(int tier) {
    if (tier == 1) {
        return 60;
    }
    if (tier == 2) {
        return 40;
    }
    return -1;
}

bool host_onstage(const BattleContext* ctx, int owner, int macro) {
    if (!ctx || owner < 0 || owner > 1 || ctx->on_stage[owner] < 0
        || ctx->on_stage[owner] >= 6) {
        return false;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    return host.soulMark.id == macro;
}

 
template <int MACRO>
void arm_machine_cap(BattleContext* ctx, int owner, int pct) {
    if (pct <= 0) {
        return;
    }
    ElfPet& host = ctx->getPet(owner);
    const int guard_key = MACRO * 100 + 9;    
    struct CapEpoch {
        int armed_epoch = -1;
    };
    if (!host.soulmark_storage.count(guard_key)) {
        host.soulmark_storage[guard_key] = CapEpoch{};
    }
    CapEpoch& guard = std::any_cast<CapEpoch&>(host.soulmark_storage[guard_key]);
    if (guard.armed_epoch == ctx->pipeline_valid_id[owner]) {
        return;    
    }
    guard.armed_epoch = ctx->pipeline_valid_id[owner];

    ctx->register_damage_effect(
        DamagePhase::CAP, owner, DamageEffectCategory::MITIGATE,
        [macro = MACRO, pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
             
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!host_onstage(c, bucket_owner, macro)) {
                return;
            }
            if (stor_get(c, stor_key(macro, bucket_owner, kSlotCat)) != kDomainMachine
                || !domain_active(c, macro, bucket_owner)) {
                return;    
            }
             
            if (d.attackerId >= 0 && d.attackerId <= 1
                && c->ws.attack_credential[d.attackerId].ignore_damage_limit) {
                return;
            }
            const int self_max = resolve_pet_max_hp(c->getPet(bucket_owner));
            const int cap = self_max > 0 ? self_max * pct / 100 : 0;
            if (cap > 0 && d.final > cap) {
                d.final = cap;
            }
        });
}

 
template <int MACRO>
void arm_heal_block_ticket(BattleContext* ctx, int owner) {
    const int opp = 1 - owner;
    const int key = stor_key(MACRO, owner, kSlotHealTicket);
    int sid = stor_get(ctx, key);
    sid = ctx->rule_center_.grant_immune(
        opp, static_cast<int>(ImmunityType::SKILL_HEAL_BLOCK), coverage_all(),  0,
         0, ctx->roundCount, sid,  false, EffectScope::TEAM,
         -1,  0,  MACRO,
        static_cast<int>(ImmunityTier::Modern),
        [macro = MACRO, owner](const BattleContext* c, int) {
             
            if (stor_get(c, stor_key(macro, owner, kSlotCat)) != kDomainDimension
                || c->roundCount >= stor_get(c, stor_key(macro, owner, kSlotExpiry))) {
                return false;
            }
            return host_onstage(c, owner, macro);
        });
    ctx->plugin_storage[key] = sid;
}

 
template <int MACRO>
void arm_watchers(BattleContext* ctx, int owner) {
    const int wired_key = stor_key(MACRO, owner, kSlotWired);
    if (stor_get(ctx, wired_key) == 1) {
        return;
    }
    ctx->plugin_storage[wired_key] = 1;

     
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SWAP, owner, ctx->roundCount,  0,
         false,
        [macro = MACRO, owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner) {
                return;    
            }
            if (!host_onstage(c, owner, macro)) {
                return;    
            }
             
             
            c->plugin_storage[stor_key(macro, owner, kSlotSwap)] = c->roundCount + 1;
        },
        WatcherScope::TEAM);

     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount,  0,
         false,
        [macro = MACRO, owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.amount <= 0) {
                return;
            }
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) {
                return;
            }
            if (!host_onstage(c, owner, macro)) {
                return;
            }
            c->plugin_storage[stor_key(macro, owner, kSlotHit)] = c->roundCount + 1;
        },
        WatcherScope::TEAM);
}

 
 
 
template <int MACRO>
EffectResult dual_enter_assign(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, MACRO);
    const int gate = db_at(row, 2, 500);
    const ElfPet& foe = ctx->getPet(1 - a.owner);
    const int cat = foe.hp > gate ? kDomainMachine : kDomainDimension;
    ctx->plugin_storage[stor_key(MACRO, a.owner, kSlotCat)] = cat;
    ctx->plugin_storage[stor_key(MACRO, a.owner, kSlotExpiry)] =
        entry_window::first(ctx) + kDomainRounds;

    const int tier = db_at(row, 0, 1);
    arm_machine_cap<MACRO>(ctx, a.owner, machine_cap_pct(tier));
    arm_heal_block_ticket<MACRO>(ctx, a.owner);
    arm_watchers<MACRO>(ctx, a.owner);
    return EffectResult::kOk;
}

 
 
 
template <int MACRO>
EffectResult dual_round_start_ppmult(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    if (stor_get(ctx, stor_key(MACRO, a.owner, kSlotSwap)) != ctx->roundCount + 1) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, MACRO);
    const int mult = db_at(row, 4, -1);
    if (mult <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.skill_pp_cost_multiplier[1 - a.owner] = mult;
    return EffectResult::kOk;
}

 
 
 
template <int MACRO>
EffectResult dual_first_mover_ppcut(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_reduce || a.owner < 0 || a.owner > 1
        || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(a.owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, MACRO);
    const int cut = db_at(row, 0, -1);
    if (cut <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->pp_reduce(ctx, 1 - a.owner, cut);    
    return EffectResult::kOk;
}

 
 
template <int MACRO>
EffectResult dual_second_mover_ppzero(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(a.owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, MACRO);
    const int count = db_at(row, 1, 1);
    if (count <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(1 - a.owner);
    std::vector<ChanceOption> slots;
    for (int i = 0; i < static_cast<int>(foe.skills.size()); ++i) {
        if (foe.skills[static_cast<std::size_t>(i)].pp > 0) {
            slots.push_back({i, 1});
        }
    }
    for (int n = 0; n < count && !slots.empty(); ++n) {
        const int slot = choose_soul_slot(*ctx, MACRO, 0, a.owner, 1 - a.owner, slots);
        (void)g_core->pp_zero_slot(ctx, 1 - a.owner, slot, a.owner);
        slots.erase(std::find_if(slots.begin(), slots.end(),
                                 [slot](const ChanceOption& option) { return option.id == slot; }));
    }
    return EffectResult::kOk;
}

 
template <int MACRO>
EffectResult dual_fmr_preempt(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    const int round_key = stor_key(MACRO, a.owner, kSlotPlRound);
    const int stamp = stor_get(ctx, round_key);
    if (stamp <= 0 || stamp != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const int amount = stor_get(ctx, stor_key(MACRO, a.owner, kSlotPlAmount));
    ctx->plugin_storage.erase(round_key);
    ctx->plugin_storage.erase(stor_key(MACRO, a.owner, kSlotPlAmount));
    if (amount > 0) {
        ctx->ws.preemptive_level[a.owner] += amount;    
    }
    return EffectResult::kOk;
}

 
template <int MACRO>
EffectResult dual_round_end_hit(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    if (!domain_active(ctx, MACRO, a.owner)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(a.owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (stor_get(ctx, stor_key(MACRO, a.owner, kSlotHit)) != ctx->roundCount + 1) {
        return EffectResult::kOk;    
    }
    const int cat = stor_get(ctx, stor_key(MACRO, a.owner, kSlotCat));
    if (cat == kDomainMachine) {
        const HostRow row = host_row(ctx, a, MACRO);
        const int pl = db_at(row, 0, -1);    
        if (pl > 0) {
             
            ctx->plugin_storage[stor_key(MACRO, a.owner, kSlotPlRound)] = ctx->roundCount + 1;
            ctx->plugin_storage[stor_key(MACRO, a.owner, kSlotPlAmount)] = pl;
        }
        return EffectResult::kOk;
    }
    if (cat == kDomainDimension && g_core && g_core->drain_hp) {
        (void)g_core->drain_hp(ctx,  a.owner,  1 - a.owner, kDrainDenom);
    }
    return EffectResult::kOk;
}

 
template <int MACRO>
EffectResult dual_round_end_domain_end(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || a.owner < 0 || a.owner > 1 || !host_onstage(ctx, a.owner, MACRO)) {
        return EffectResult::kOk;
    }
    const int expiry = stor_get(ctx, stor_key(MACRO, a.owner, kSlotExpiry));
    if (stor_get(ctx, stor_key(MACRO, a.owner, kSlotCat)) == kDomainNone
        || ctx->roundCount != expiry - 1) {
        return EffectResult::kOk;    
    }
     
    ctx->plugin_storage[stor_key(MACRO, a.owner, kSlotCat)] = kDomainNone;
    ctx->plugin_storage[stor_key(MACRO, a.owner, kSlotExpiry)] = 0;

    const HostRow row = host_row(ctx, a, MACRO);
    const int shield = db_at(row, 5, -1);
    const int cover = db_at(row, 6, -1);
    ElfPet& self = ctx->getPet(a.owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;    
    }
    if (shield > 0) {
        self.shield_bank_.add(ShieldBank::kSoulShieldPriority, shield,  MACRO,
                               0);
    }
    if (cover > 0) {
         
        if constexpr (MACRO == kTier1935)
            self.hood_bank_.add(ShieldBank::kSoulShieldPriority, cover, MACRO, 0);
        self.cover += cover;    
    }
    return EffectResult::kOk;
}

 
EffectResult dual_enter_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_enter_assign<kTier1780>(ctx, a);
}
EffectResult dual_enter_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_enter_assign<kTier1935>(ctx, a);
}
EffectResult dual_ppmult_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_round_start_ppmult<kTier1780>(ctx, a);
}
EffectResult dual_ppmult_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_round_start_ppmult<kTier1935>(ctx, a);
}
EffectResult dual_ppcut_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_first_mover_ppcut<kTier1780>(ctx, a);
}
EffectResult dual_ppcut_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_first_mover_ppcut<kTier1935>(ctx, a);
}
EffectResult dual_ppzero_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_second_mover_ppzero<kTier1780>(ctx, a);
}
EffectResult dual_ppzero_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_second_mover_ppzero<kTier1935>(ctx, a);
}
EffectResult dual_fmr_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_fmr_preempt<kTier1780>(ctx, a);
}
EffectResult dual_fmr_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_fmr_preempt<kTier1935>(ctx, a);
}
EffectResult dual_hit_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_round_end_hit<kTier1780>(ctx, a);
}
EffectResult dual_hit_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_round_end_hit<kTier1935>(ctx, a);
}
EffectResult dual_end_1780(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_round_end_domain_end<kTier1780>(ctx, a);
}
EffectResult dual_end_1935(BattleContext* ctx, const SoulNodeArgs& a) {
    return dual_round_end_domain_end<kTier1935>(ctx, a);
}

}   

 
 
 
SOUL_PROGRAM(kTier1780,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &dual_enter_1780,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_START, &dual_ppmult_1780),
              SOUL_NODE(State::BATTLE_FIRST_ACTION_START, &dual_ppcut_1780),
              SOUL_NODE(State::BATTLE_SECOND_ACTION_START, &dual_ppzero_1780),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &dual_fmr_1780),
              SOUL_NODE(State::BATTLE_ROUND_END, &dual_hit_1780),
              SOUL_NODE(State::BATTLE_ROUND_END, &dual_end_1780,
                         false,  false, SoulScope::STAGE,
                         true)});
SOUL_PROGRAM(kTier1935,
             {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &dual_enter_1935,
                         false,  true),
              SOUL_NODE(State::BATTLE_ROUND_START, &dual_ppmult_1935),
              SOUL_NODE(State::BATTLE_FIRST_ACTION_START, &dual_ppcut_1935),
              SOUL_NODE(State::BATTLE_SECOND_ACTION_START, &dual_ppzero_1935),
              SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &dual_fmr_1935),
              SOUL_NODE(State::BATTLE_ROUND_END, &dual_hit_1935),
              SOUL_NODE(State::BATTLE_ROUND_END, &dual_end_1935,
                         false,  false, SoulScope::STAGE,
                         true)});
