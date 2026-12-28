 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>
#include <primitives/battle_primitives.h>

namespace {

 
constexpr int kWire1430Base = 990398000;   
constexpr int kAudit759Base = 990398100;   
constexpr int kFlag759Base  = 990398200;   
constexpr int kAudit1430Base = 990398300;  
constexpr int kStamp1430Base = 990398400;  
constexpr int kUntil1430Base = 990398500;  

 
constexpr int k848DenomFallback  = 2;     
constexpr int k848CutFallback    = 2;     
constexpr int k759PctFallback    = 50;    
constexpr int k759PreemptFallback = 2;    
constexpr int k759CountFallback  = 1;     
constexpr int k918CountFallback  = 1;     
constexpr int k918PctFallback    = 25;    
constexpr int k1430FullFallback  = 2;     
constexpr int k1430NotFallback   = 1;     
constexpr int k1430LoFallback    = 100;   
constexpr int k1430HiFallback    = 400;
constexpr int k1430SleepGateFallback = 200;  
constexpr int k1430AttachPctFallback = 100;  
constexpr int k1430StampGateFallback = 300;  
constexpr int k1430SleepPct      = 100;   

 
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

int flag_of(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

 
 
void pp_zero_random_slots(BattleContext* ctx, int mark_id, int subsite,
                          int target, int actor, int count) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || count <= 0) {
        return;
    }
    int done = 0;
    int guard = 0;
    while (done < count && guard < 100) {
        ++guard;
        const int slot = choose_soul_range(*ctx, mark_id, subsite, actor, target, 0, 4);
        if (g_core->pp_zero_slot(ctx, target, slot, actor) ==
            PpReduceResult::SUCCESS) {
            ++done;
        }
    }
}

 
int def_sum(const ElfPet& pet) {
    return pet.numericalBase[NumericalPropertyIndex::DEFENSE]
         + pet.numericalBase[NumericalPropertyIndex::SPECIAL_DEFENSE];
}

 
bool in_dualdef_boost(const BattleContext* ctx, int side) {
    return ctx->ability_levels[side][2] > 0 && ctx->ability_levels[side][3] > 0;
}

 
EffectResult k848_enter_pp_cut(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_reduce) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 848)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    const HostRow row = host_row(ctx, a, 848);
    const int denom = db_at(row, 0, k848DenomFallback);    
    const int cut = db_at(row, 1, k848CutFallback);        
    if (denom <= 0 || cut <= 0 || max_hp <= 0 || self.hp <= 0) {
        return EffectResult::kOk;
    }
     
    if (self.hp * denom <= max_hp) {
        return EffectResult::kOk;    
    }
    (void)g_core->pp_reduce(ctx, 1 - owner, cut);
    return EffectResult::kOk;
}

 
EffectResult k759_round_start_roll(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 759)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 759);
    const int pct = db_at(row, 0, k759PctFallback);        
    if (pct <= 0) {
        ctx->plugin_storage[kAudit759Base + owner] = 0;
        ctx->plugin_storage[kFlag759Base + owner] = 0;
        return EffectResult::kOk;
    }
    const bool hit = roll_soul_percent(*ctx, 759, 0, owner, owner, pct);
    ctx->plugin_storage[kAudit759Base + owner] = hit ? 1 : 0;
    ctx->plugin_storage[kFlag759Base + owner] = hit ? 1 : 0;
    return EffectResult::kOk;
}

 
EffectResult k759_fmr_preempt(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 759)) {
        return EffectResult::kOk;
    }
    const auto it = ctx->plugin_storage.find(kFlag759Base + owner);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second, 0) != 1) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 759);
    const int preempt = db_at(row, 1, k759PreemptFallback);    
    if (preempt > 0) {
        ctx->ws.preemptive_level[owner] += preempt;
    }
    ctx->plugin_storage.erase(it);    
    return EffectResult::kOk;
}

 
EffectResult k759_round_end_pp_zero(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 759)) {
        return EffectResult::kOk;
    }
    if (ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 759);
    const int count = db_at(row, 2, k759CountFallback);    
    pp_zero_random_slots(ctx, 759, 1, 1 - owner, owner, count);
    return EffectResult::kOk;
}

 
EffectResult k918_grant_immune(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 918)) {
        return EffectResult::kOk;
    }
    int slot = a.host_slot;
    if (slot < 0 || slot > 5) {
        slot = ctx->find_pet_with_soulmark(owner, 918);
    }
    if (slot < 0 || slot > 5) {
        return EffectResult::kOk;
    }
     
     
    auto not_dual_boost = [owner, slot](const BattleContext* c, int) {
        if (!c || c->on_stage[owner] != slot) {
            return false;
        }
        return !in_dualdef_boost(c, owner);
    };
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  1,
                         918100,  true,
                        EffectScope::ON_STAGE,  0,
                         918, ImmunityTier::Modern,
                        not_dual_boost);
    return EffectResult::kOk;
}

 
EffectResult k918_round_end_pp_zero(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 918)) {
        return EffectResult::kOk;
    }
    if (ctx->is_second_mover(owner)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 918);
    const int count = db_at(row, 0, k918CountFallback);    
    pp_zero_random_slots(ctx, 918, 0, 1 - owner, owner, count);
    return EffectResult::kOk;
}

 
EffectResult k918_round_end_fixed_heal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->deal_pink_damage || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 918)) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
    const HostRow row = host_row(ctx, a, 918);
    const int pct = db_at(row, 1, k918PctFallback);    
    if (pct <= 0) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const ElfPet& foe = ctx->getPet(1 - owner);
    if (self.hp <= 0 || foe.hp <= 0) {
        return EffectResult::kOk;
    }
    const int amount = def_sum(self) * pct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->deal_pink_damage(ctx, 1 - owner, amount, DamageKind::FIXED,
                                   owner);
    (void)g_core->heal_amount(ctx, owner, amount);
    return EffectResult::kOk;
}

 
EffectResult k1430_round_start_pp(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->pp_reduce) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1430)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const HostRow row = host_row(ctx, a, 1430);
    const int cut_full = db_at(row, 0, k1430FullFallback);     
    const int cut_part = db_at(row, 1, k1430NotFallback);      
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0 || self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int cut = (self.hp >= max_hp) ? cut_full : cut_part;
    if (cut <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->pp_reduce(ctx, 1 - owner, cut);
    return EffectResult::kOk;
}

 
EffectResult k1430_round_end_heal(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 1430)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, a, 1430);
    const int lo = db_at(row, 2, k1430LoFallback);         
    const int hi = db_at(row, 3, k1430HiFallback);         
    const int sleep_gate = db_at(row, 4, k1430SleepGateFallback);   
    const int stamp_gate = db_at(row, 6, k1430StampGateFallback);   
    if (lo <= 0 || hi < lo) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    if (self.hp <= 0) {
        return EffectResult::kOk;
    }
    const int amount = choose_soul_range(*ctx, 1430, 0, owner, owner, lo, hi);
    ctx->plugin_storage[kAudit1430Base + owner] = amount;    
    (void)g_core->heal_amount(ctx, owner, amount);
    const int opp = 1 - owner;
    if (amount < sleep_gate) {
         
        if (g_core->apply_anomaly_checked) {
            (void)g_core->apply_anomaly_checked(
                ctx, opp, static_cast<int>(AbnormalStatusId::Sleep),
                random_anomaly_duration(), owner, k1430SleepPct,
                ChanceSource::SoulMark);
        }
    }
    if (amount > stamp_gate && !ctx->is_boss_challenge) {
         
         
        ctx->plugin_storage[kStamp1430Base + owner] = amount;
        ctx->plugin_storage[kUntil1430Base + owner] = ctx->roundCount + 1;
    }
    return EffectResult::kOk;
}

 
EffectResult k1430_arm_attach(BattleContext* ctx, const SoulNodeArgs& a) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = a.owner;
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kWire1430Base + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.emplace(key, 1);
    ctx->register_default_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || !d.isRed || d.final <= 0) {
                return;    
            }
            if (!onstage_has_soul_mark(c, owner, 1430) || c->is_boss_challenge) {
                return;    
            }
            const int stamp = flag_of(c, kStamp1430Base + owner);
            const int until = flag_of(c, kUntil1430Base + owner);
            if (stamp <= 0 || until <= 0 || c->roundCount != until) {
                return;    
            }
             
            constexpr int kAttachPctIdx = 5;
            const int slot = c->find_pet_with_soulmark(owner, 1430);
            if (slot < 0 || slot > 5) {
                return;
            }
            const std::vector<int>& db =
                c->seerRobot[owner].elfPets[slot].soulMark.args.owned_int_args;
            const int pct = (kAttachPctIdx < static_cast<int>(db.size()))
                                ? db[kAttachPctIdx] : k1430AttachPctFallback;
            if (pct <= 0) {
                return;
            }
            c->plugin_storage.erase(kStamp1430Base + owner);    
            c->plugin_storage.erase(kUntil1430Base + owner);
            const int dmg = stamp * pct / 100;
            if (dmg > 0 && g_core && g_core->deal_pink_damage) {
                (void)g_core->deal_pink_damage(c, 1 - owner, dmg,
                                               DamageKind::PERCENT_VALUE, owner);
            }
        });
    return EffectResult::kOk;
}

}   

 
 
SOUL_PROGRAM(848, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k848_enter_pp_cut,
                              false,  false, SoulScope::STAGE,
                              false)});

SOUL_PROGRAM(759, {SOUL_NODE(State::BATTLE_ROUND_START, &k759_round_start_roll,
                              false,  false, SoulScope::STAGE,
                              false),
                   SOUL_NODE(State::BATTLE_FIRST_MOVE_RIGHT, &k759_fmr_preempt,
                              false,  false, SoulScope::STAGE,
                              false),
                   SOUL_NODE(State::BATTLE_ROUND_END, &k759_round_end_pp_zero,
                              false,  false, SoulScope::STAGE,
                              false)});

SOUL_PROGRAM(918, {SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k918_grant_immune,
                              false,  false, SoulScope::STAGE,
                              false),
                   SOUL_NODE(State::BATTLE_ROUND_START, &k918_grant_immune,
                              false,  false, SoulScope::STAGE,
                              false),
                   SOUL_NODE(State::BATTLE_ROUND_END, &k918_round_end_pp_zero,
                              false,  false, SoulScope::STAGE,
                              false),
                   SOUL_NODE(State::BATTLE_ROUND_END, &k918_round_end_fixed_heal,
                              false,  false, SoulScope::STAGE,
                              true)});

SOUL_PROGRAM(1430, {SOUL_NODE(State::BATTLE_ROUND_START, &k1430_round_start_pp,
                               false,  false, SoulScope::STAGE,
                               false),
                    SOUL_NODE(State::BATTLE_ROUND_END, &k1430_round_end_heal,
                               false,  false, SoulScope::STAGE,
                               false),
                    SOUL_NODE(State::OPERATION_ENTER_EXIT_STAGE, &k1430_arm_attach,
                               false,  true, SoulScope::STAGE,
                               true)});
