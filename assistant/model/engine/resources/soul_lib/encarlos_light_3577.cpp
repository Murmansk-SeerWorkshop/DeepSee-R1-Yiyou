 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

constexpr int kMarkId = 1164;    
constexpr double kMinRestraint = 2.0;
constexpr int kDamageThreshold = 280;
constexpr int kMirrorSealNodeId = kMarkId * 100 + 90;    

 
constexpr int kArmGuardKey = 990116401;    
 
 
constexpr int kSealRoundParityKey = 990116421;    
constexpr int kSealSlotParityKey = 990116431;     
constexpr int kCritRoundKey = 990116407;   
constexpr int kCureRoundKey = 990116409;   
 
constexpr int kBlessUsedKey = 990116402;
 
constexpr int kBoostChargeKey = 990116404;

EffectResult encarlos_1164_restraint_lock(BattleContext* ctx, const EffectArgs& args);

 
int flow_mover(BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    if (ctx->currentState == State::BATTLE_FIRST_SKILL_EFFECT
        || ctx->currentState == State::BATTLE_FIRST_BEFORE_SKILL_HIT
        || ctx->currentState == State::BATTLE_FIRST_ON_SKILL_HIT
        || ctx->currentState == State::BATTLE_FIRST_ACTION_END) {
        return ctx->is_second_mover(0) ? 1 : 0;
    }
    if (ctx->currentState == State::BATTLE_SECOND_SKILL_EFFECT
        || ctx->currentState == State::BATTLE_SECOND_BEFORE_SKILL_HIT
        || ctx->currentState == State::BATTLE_SECOND_ON_SKILL_HIT
        || ctx->currentState == State::BATTLE_SECOND_ACTION_END) {
        if (ctx->is_second_mover(0) == ctx->is_second_mover(1)) {
            return -1;
        }
        return ctx->is_second_mover(0) ? 0 : 1;
    }
    return -1;
}

bool used_attack_skill(BattleContext* ctx, int mover) {
    const int idx = ctx->roundChoice[mover][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(mover).skills.size())) {
        return false;
    }
    const Skills& used = ctx->getPet(mover).skills[static_cast<std::size_t>(idx)];
    return used.type != SkillType::Attribute;
}

 
EffectResult encarlos_1164_restraint_lock(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int mover = flow_mover(ctx);
    if (mover < 0 || mover != owner) {
        return EffectResult::kOk;
    }
    if (!used_attack_skill(ctx, mover)) {
        return EffectResult::kOk;
    }
    if (!ctx->ws.skill_resolution_flags[mover].allowAttackDamagePipeline) {
        return EffectResult::kOk;    
    }
     
    const double natural = g_core && g_core->restraint_multiplier
        ? g_core->restraint_multiplier(ctx->ws.skill_element_view[mover],
                                       ctx->ws.view_elementalAttributes[1 - mover])
        : 1.0;
    ctx->ws.restraint_view[mover] = natural < kMinRestraint ? kMinRestraint : natural;
    return EffectResult::kOk;
}

 
EffectResult encarlos_1164_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += 1;
    return EffectResult::kOk;
}

 
 
EffectResult encarlos_1164_stat_drop_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::STAT_DROP, coverage_all(),  0,
                         99,  kMarkId,
                         false, EffectScope::ON_STAGE,  0,
                         kMarkId);
    return EffectResult::kOk;
}

 
EffectResult encarlos_1164_threshold_branch(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int mover = flow_mover(ctx);
    if (mover < 0 || mover != owner) {
        return EffectResult::kOk;
    }
    if (!used_attack_skill(ctx, mover)) {
        return EffectResult::kOk;
    }
     
     
    const int foe = 1 - owner;
    const int dealt = ctx->ws.round_taken_attack_damage[foe];
    if (dealt > kDamageThreshold) {
         
        if (g_core && g_core->deal_pink_damage) {
            const int max_hp = resolve_pet_max_hp(ctx->getPet(foe));
            g_core->deal_pink_damage(ctx, foe, max_hp / 3, DamageKind::PERCENT_VALUE, owner);
        }
        const int seal_round = ctx->roundCount + 1;
        const int parity = seal_round & 1;
        ctx->plugin_storage[kSealRoundParityKey + owner * 2 + parity] = seal_round;
        ctx->plugin_storage[kSealSlotParityKey + owner * 2 + parity] = ctx->on_stage[foe];
    } else if (dealt < kDamageThreshold) {
         
        if (g_core && g_core->drain_hp) {
            g_core->drain_hp(ctx, owner, foe, 3);
        }
        ctx->plugin_storage[kCritRoundKey + owner] = ctx->roundCount + 1;
    }
    return EffectResult::kOk;
}

 
EffectResult encarlos_1164_seal_gate(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    int owner = -1;    
    int bucket_owner = -1;
    if (args.int_args && args.int_count >= 2) {
        owner = args.int_args[0];
        bucket_owner = args.int_args[1];
    }
    if (owner < 0 || owner > 1 || bucket_owner != (1 - owner)) {
        return EffectResult::kOk;
    }
    const int mover = flow_mover(ctx);
    if (mover != bucket_owner) {
        return EffectResult::kOk;
    }
    const int parity = ctx->roundCount & 1;
    auto rd = ctx->plugin_storage.find(kSealRoundParityKey + owner * 2 + parity);
    if (rd == ctx->plugin_storage.end()
        || any_int_or(rd->second) != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    auto sl = ctx->plugin_storage.find(kSealSlotParityKey + owner * 2 + parity);
    if (sl == ctx->plugin_storage.end()
        || any_int_or(sl->second) != ctx->on_stage[mover]) {
        return EffectResult::kOk;    
    }
     
     
     
    if (ctx->roundChoice[mover][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[mover][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(mover).skills.size())) {
        return EffectResult::kOk;
    }
    const Skills& used = ctx->getPet(mover).skills[static_cast<std::size_t>(idx)];
    if (used.type != SkillType::Attribute) {
        return EffectResult::kOk;    
    }
     
    g_core->seal_skill(ctx,  owner,  mover,  kMarkId,
                        true,  false,  1,
                        0,  true,  -1,
                       EffectScope::ON_STAGE,  false,  100,
                        false);
    return EffectResult::kOk;
}

 
EffectResult encarlos_1164_crit_gate(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int mover = flow_mover(ctx);
    if (mover < 0 || mover != owner) {
        return EffectResult::kOk;
    }
    auto rd = ctx->plugin_storage.find(kCritRoundKey + owner);
    if (rd == ctx->plugin_storage.end()
        || any_int_or(rd->second) != ctx->roundCount) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    ctx->plugin_storage[kCritRoundKey + owner] = -1;
    return EffectResult::kOk;
}

 
 
EffectResult encarlos_1164_blessing_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    const int mover = flow_mover(ctx);
    if (mover < 0 || mover != owner) {
        return EffectResult::kOk;
    }
    if (!used_attack_skill(ctx, mover)) {
        return EffectResult::kOk;    
    }
    if (ctx->ws.skill_exec_result[owner] == SkillExecResult::SKILL_INVALID) {
        return EffectResult::kOk;    
    }
    ElfPet& self = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]];
    auto it = self.on_stage_storage.find(kBoostChargeKey);
    if (it == self.on_stage_storage.end()) {
        return EffectResult::kOk;
    }
    const int left = any_int_or(it->second);
    if (left <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[owner] += 150;
    self.on_stage_storage[kBoostChargeKey] = left - 1;
    return EffectResult::kOk;
}

 
 
constexpr int kCompletedPhase = 990116441;
EffectResult encarlos_1164_round_end_cure(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !g_core || !g_core->dispel_active_anomalies) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->currentState == State::BATTLE_ROUND_END) {
        ctx->plugin_storage[kCompletedPhase + owner] = ctx->roundCount;
    } else {
        auto phase = ctx->plugin_storage.find(kCompletedPhase + owner);
        if (phase == ctx->plugin_storage.end() || any_int_or(phase->second) != ctx->roundCount) {
            return EffectResult::kOk;
        }
    }
    auto rd = ctx->plugin_storage.find(kCureRoundKey + owner);
    if (rd == ctx->plugin_storage.end()
        || any_int_or(rd->second) != ctx->roundCount) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[kCureRoundKey + owner] = -1;
     
    ctx->getPet(owner).on_stage_storage[kBoostChargeKey] = 3;
    g_core->dispel_active_anomalies(ctx, owner);
    return EffectResult::kOk;
}

 
EffectResult encarlos_1164_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int guard = kArmGuardKey + owner;
    if (ctx->plugin_storage.count(guard)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[guard] = true;

     
     
    auto bless = [owner](BattleContext* c, int side, int slot) {
        if (!c || side != owner || c->is_death_registered(side, slot)) return false;
        auto& pet = c->seerRobot[side].elfPets[slot];
        if (pet.soulMark.id != kMarkId || pet.hp > 0) return false;
        auto [it, first] = pet.soulmark_storage.try_emplace(kBlessUsedKey, c->roundCount);
        if (first) c->plugin_storage[kCureRoundKey + owner] = c->roundCount;
        if (any_int_or(it->second, -1) != c->roundCount) return false;
        pet.hp = 1;
        return true;
    };
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, ctx->roundCount, 0, false,
        [owner, bless](BattleContext* c, const BattleEvent& ev) {
            if (ev.target == owner && ev.amount > 0 &&
                (ev.slot < 0 || ev.slot == c->on_stage[owner]))
                bless(c, owner, c->on_stage[owner]);
        }, WatcherScope::TEAM);
    if (g_core && g_core->register_death_interceptor) {
        DeathInterceptor ic;
        ic.source_effect_id = kMarkId;
        ic.owner = owner;
        ic.sees_hp_consume = false;
        ic.fn = [bless](BattleContext* c, int side, int slot, int, DefeatCause) {
            return bless(c, side, slot);
        };
        g_core->register_death_interceptor(ctx, ic);
    }

     
    {
        const int foe = 1 - owner;
        auto make_mirror = [&](State st) {
            Effect wrapper(kMirrorSealNodeId, 0, foe,  -1,
                           EffectArgs(std::vector<int>{owner, foe}),
                           &encarlos_1164_seal_gate);
            auto ce = std::make_unique<ContinuousEffect>(
                wrapper, st, foe,  -1, ctx->roundCount);
            ce->source_id_ = kMarkId;
            ce->scope_ = EffectScope::TEAM;
            ce->once_ = false;
            ctx->register_soulmark_effect(st, foe, std::move(ce));
        };
        make_mirror(State::BATTLE_FIRST_BEFORE_SKILL_HIT);
        make_mirror(State::BATTLE_SECOND_BEFORE_SKILL_HIT);
    }
    return EffectResult::kOk;
}

}   

SOUL_PROGRAM(kMarkId,
             {SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &encarlos_1164_arm,
                               false,  false, SoulScope::ROSTER),
              SoulMarkNodeRef(State::BATTLE_ROUND_START, &encarlos_1164_stat_drop_immune,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &encarlos_1164_priority,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_SKILL_EFFECT, &encarlos_1164_restraint_lock,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_SKILL_EFFECT, &encarlos_1164_restraint_lock,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_ACTION_END, &encarlos_1164_threshold_branch,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_ACTION_END, &encarlos_1164_threshold_branch,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_BEFORE_SKILL_HIT, &encarlos_1164_crit_gate,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_BEFORE_SKILL_HIT, &encarlos_1164_crit_gate,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_FIRST_ON_SKILL_HIT, &encarlos_1164_blessing_boost,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_SECOND_ON_SKILL_HIT, &encarlos_1164_blessing_boost,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_ROUND_END, &encarlos_1164_round_end_cure,
                               false,  false, SoulScope::STAGE),
              SoulMarkNodeRef(State::BATTLE_OLD_ROUND_END_1, &encarlos_1164_round_end_cure,
                               false,  false, SoulScope::STAGE)});
