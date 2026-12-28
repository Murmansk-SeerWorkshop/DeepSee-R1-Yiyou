 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <abnormal-system/abnormal-types.h>

void sv_261be166_kabuda_enter(BattleContext*,int,int);
EffectResult sv_261be166_kabuda_after(BattleContext*,const EffectArgs&);

namespace {

constexpr int kBleedId = static_cast<int>(AbnormalStatusId::Bleed);
constexpr int kKindRed = 0;    
constexpr int kKindFixed = 1;
constexpr int kKindPercent = 2;

struct HostRow {
    const std::vector<int>* db = nullptr;
    int monster_id = 0;
};

HostRow host_row(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    HostRow row;
    if (!ctx) {
        return row;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return row;
    }
    int slot = resolve_subject_slot_from_args(args);
    if (slot < 0) {
        slot = ctx->find_pet_with_soulmark(owner, mark_id);
    }
    if (slot < 0 || slot > 5) {
        return row;
    }
    const ElfPet& host = ctx->seerRobot[owner].elfPets[slot];
    row.db = &host.soulMark.args.owned_int_args;
    row.monster_id = host.soulMark.monster_id;
    return row;
}

int db_at(const HostRow& row, int idx, int fallback) {
    if (row.db && idx >= 0 && idx < static_cast<int>(row.db->size())) {
        return (*row.db)[idx];
    }
    return fallback;
}

bool armed_this_epoch(BattleContext* ctx, int owner, int storage_key) {
    ElfPet& pet = ctx->getPet(owner);
    auto it = pet.soulmark_storage.find(storage_key);
    if (it == pet.soulmark_storage.end()) {
        it = pet.soulmark_storage.emplace(storage_key, int{-1}).first;
    }
    int* armed_epoch = std::any_cast<int>(&it->second);
    if (!armed_epoch) {
        return true;
    }
    if (*armed_epoch == ctx->pipeline_valid_id[owner]) {
        return true;
    }
    *armed_epoch = ctx->pipeline_valid_id[owner];
    return false;
}

bool armed_once(BattleContext* ctx, int owner, int key) {
    if (ctx->plugin_storage.count(key)) {
        return true;
    }
    ctx->plugin_storage.emplace(key, 1);
    return false;
}

bool opponent_has_any_boost(BattleContext* ctx, int owner) {
    const int opp = ctx->opponent(owner);
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] > 0) {
            return true;
        }
    }
    return false;
}

bool opponent_bleeding(BattleContext* ctx, int owner) {
    return g_core && g_core->has_active_anomaly
        && g_core->has_active_anomaly(ctx, ctx->opponent(owner), kBleedId);
}

 
 
 
 
uint64_t control_anomaly_mask() {
    uint64_t mask = 0;
    for (int id = 0; id <= 43; ++id) {
        if (abnormal_status_kind(static_cast<AbnormalStatusId>(id))
            == AbnormalStatusKind::Control) {
            mask |= (1ULL << id);
        }
    }
    return mask;
}

 

EffectResult super_round_start(BattleContext* ctx, const EffectArgs& args, int mark_id,
                               int amp_pct) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, mark_id)) {
        return EffectResult::kOk;
    }
    const bool no_boost = !opponent_has_any_boost(ctx, owner);
    const int foe=ctx->opponent(owner);
    const bool super=ctx->getPet(owner).id==4829;
    const bool no_round = !ctx->has_round_effects(foe) && !(super && ctx->rule_center_.has_round_type(foe));
     
    if (super) ctx->getPet(owner).on_stage_storage[1880010]=int(no_round);
    if (no_boost && amp_pct > 0) {
        ctx->ws.damage_add_pct[owner] += amp_pct;    
    }
     
    ctx->plugin_storage[900000000 + mark_id * 10 + owner] = int{no_boost && no_round ? 1 : 0};
    return EffectResult::kOk;
}

EffectResult soulmark_2441_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 2441);
     
    return super_round_start(ctx, args, 2441, db_at(row, 1, 40));
}

 
EffectResult super_preempt(BattleContext* ctx, const EffectArgs& args, int mark_id) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, mark_id)) {
        return EffectResult::kOk;
    }
    auto& pet=ctx->getPet(owner);
    if (pet.id==4829 ? any_int_or(pet.on_stage_storage[1880010])!=0
                     : !ctx->has_round_effects(ctx->opponent(owner))) {
        ctx->ws.preemptive_level[owner] += 1;
    }
    return EffectResult::kOk;
}

EffectResult soulmark_2441_preempt(BattleContext* ctx, const EffectArgs& args) {
    return super_preempt(ctx, args, 2441);
}

 
EffectResult soulmark_2441_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 2441)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 2441);
    if (row.monster_id != 4829) {
        return EffectResult::kOk;    
    }
    const int key = 900000000 + 2441 * 10 + owner;
    const int flag = any_int_or(ctx->plugin_storage[key], 0);
    if (flag == 1 && ctx->getPet(owner).hp>0 && g_core && g_core->heal_amount) {
        const int max_hp = resolve_pet_max_hp(ctx->getPet(owner));
        g_core->heal_amount(ctx, owner, max_hp / 3);
    }
    ctx->plugin_storage[key] = int{0};
    return EffectResult::kOk;
}

 
EffectResult super_drain(BattleContext* ctx, const EffectArgs& args, int mark_id,
                         bool attack_only) {
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, mark_id)) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    if (attack_only) {
        const int idx = ctx->roundChoice[owner][1];
        if (idx < 0 || idx >= 5 || ctx->getPet(owner).skills[idx].type == SkillType::Attribute) {
            return EffectResult::kOk;
        }
    }
    if (g_core && g_core->drain_hp) {
        g_core->drain_hp(ctx, owner, ctx->opponent(owner),  5);
    }
    return EffectResult::kOk;
}

EffectResult soulmark_2441_drain(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 2441);
    if (row.monster_id == 4829) return EffectResult::kOk;  
    return super_drain(ctx, args, 2441, false);
}

 
EffectResult soulmark_2441_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 2441)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 2441);
    if (row.monster_id != 4829) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 2441 * 100 + 1)) {
        return EffectResult::kOk;
    }
    const ElfPet& self = ctx->getPet(owner);
    const int max_hp = resolve_pet_max_hp(self);
    if (max_hp <= 0) {
        return EffectResult::kOk;
    }
    const int units = self.hp * 10 / (max_hp * 3);
     
    const int segments = units + int(units > 0 && ctx->currentState == State::CHOOSE_AFTER_DEATH);
    sv_261be166_kabuda_enter(ctx, owner, segments);
    if (segments <= 0) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         1 << 0  , segments,
                        2441 * 10, true, EffectScope::ON_STAGE, 0, 2441);
    return EffectResult::kOk;
}

 

 
bool kind_already_hit(BattleContext* ctx, int owner, int kind) {
    return any_int_or(ctx->plugin_storage[800000000 + ctx->roundCount * 8 + owner * 4 + kind],
                      0) == 1;
}

void mark_kind_hit(BattleContext* ctx, int owner, int kind) {
    ctx->plugin_storage[800000000 + ctx->roundCount * 8 + owner * 4 + kind] = int{1};
}

int kinds_hit_count(BattleContext* ctx, int owner) {
    int n = 0;
    for (int k = 0; k < 3; ++k) {
        n += kind_already_hit(ctx, owner, k) ? 1 : 0;
    }
    return n;
}

EffectResult soulmark_2442_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 2442 * 100 + 9)) {
        return EffectResult::kOk;
    }
    const HostRow row = host_row(ctx, args, 2442);
    const int pct = db_at(row, 1, 25);
    if (pct <= 0) {
        return EffectResult::kOk;
    }
     
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, owner, DamageEffectCategory::MITIGATE,
        [owner, pct](BattleContext* c, int bucket_owner) {
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != bucket_owner || !d.isRed || d.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 2442)
                || opponent_bleeding(c, bucket_owner)) {
                return;
            }
            const int mult = kinds_hit_count(c, bucket_owner) >= 2 && !kind_already_hit(c, bucket_owner, kKindRed) ? 2 : 1;
            d.reduce_general(pct * mult);
            mark_kind_hit(c, bucket_owner, kKindRed);
        });
     
    ctx->register_pink_damage_effect(
        PinkDamagePhase::REDUCE_EXTRA, owner,
        [owner, pct](BattleContext* c, int bucket_owner) {
            PinkDamageResolved& p = c->resolvedPink;
            if (p.target != bucket_owner || p.final <= 0) {
                return;
            }
            if (!onstage_has_soul_mark(c, bucket_owner, 2442)
                || opponent_bleeding(c, bucket_owner)) {
                return;
            }
            const int kind =
                p.tier == PinkDamageTier::FIXED ? kKindFixed : kKindPercent;
            const int mult = kinds_hit_count(c, bucket_owner) >= 2 && !kind_already_hit(c, bucket_owner, kind) ? 2 : 1;
            p.final = p.final * (100 - pct * mult) / 100;
            mark_kind_hit(c, bucket_owner, kind);
        });
    return EffectResult::kOk;
}

 
EffectResult soulmark_2442_round_start(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 2442)) {
        return EffectResult::kOk;
    }
    if (!opponent_bleeding(ctx, owner)) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                        control_anomaly_mask(), 1, 2442 * 10, true,
                        EffectScope::ON_STAGE, 0, 2442);
    return EffectResult::kOk;
}

 
EffectResult soulmark_4830_enter(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 2442)) {
        return EffectResult::kOk;
    }
    if (armed_this_epoch(ctx, owner, 2442 * 100 + 3)) {
        return EffectResult::kOk;
    }
    const int foe = ctx->opponent(owner);
    const ElfPet& opp = ctx->getPet(foe);
    const int opp_max = resolve_pet_max_hp(opp);
    if (opp_max <= 0 || !g_core || !g_core->apply_anomaly) {
        return EffectResult::kOk;
    }
    const int segments = opp.hp * 10 / (opp_max * 3);    
    if (segments <= 0) {
        return EffectResult::kOk;
    }
    if (opponent_bleeding(ctx, owner)) {
        if (g_core->set_anomaly_rounds) {
            const int cur_end = g_core->get_abnormal_status_end_round
                                    ? g_core->get_abnormal_status_end_round(ctx, foe, kBleedId)
                                    : 0;
            const int cur_left = cur_end > ctx->roundCount ? cur_end - ctx->roundCount : 0;
            g_core->set_anomaly_rounds(ctx, foe, kBleedId, cur_left + segments);
        }
         
        ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(), 0, 1,
                            2442 * 10 + 1, true, EffectScope::ON_STAGE, 0, 2442);
    } else {
        g_core->apply_anomaly(ctx, foe, kBleedId, segments, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_4830_round_end(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1 || !onstage_has_soul_mark(ctx, owner, 2442)) {
        return EffectResult::kOk;
    }
    const int foe = ctx->opponent(owner);
    int amount = 100;
    if (g_core && g_core->get_abnormal_status_end_round) {
        const int cur_end = g_core->get_abnormal_status_end_round(ctx, foe, kBleedId);
        if (cur_end > ctx->roundCount) {
            amount += (cur_end - ctx->roundCount) * 100;
        }
    }
    (void)g_core->drain_hp_amount(ctx, owner, foe, amount);
    return EffectResult::kOk;
}

}   

 
SOUL_PROGRAM(2441, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2441_enter,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2441_round_start),
                   SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &soulmark_2441_preempt),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_2441_round_end),
                   SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &soulmark_2441_drain),
                   SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &soulmark_2441_drain),
                   SoulMarkNodeRef(State::BATTLE_FIRST_AFTER_ACTION, &sv_261be166_kabuda_after, false, false, SoulScope::STAGE, true),
                   SoulMarkNodeRef(State::BATTLE_SECOND_AFTER_ACTION, &sv_261be166_kabuda_after, false, false, SoulScope::STAGE, true)});
SOUL_PROGRAM(2442, {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2442_arm,
                     false,  true),
                   SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_4830_enter,
                     false,  true),
                   SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2442_round_start),
                   SoulMarkNodeRef(State::BATTLE_ROUND_END, &soulmark_4830_round_end)});
