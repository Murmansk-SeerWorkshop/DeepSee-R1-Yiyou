 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "foe_bound.h"
#include "common.h"

namespace {

 
constexpr int kArtemisMarkId = 2354;
 
constexpr int kMarkSideKey = 990474511;
constexpr int kMarkSlotKey = 990474512;
constexpr int kHuntSoulKey = 990474501;

 
int marked_slot_of(BattleContext* ctx, int owner) {
    const int slot = ctx->on_stage[owner];
    auto& storage = ctx->seerRobot[owner].elfPets[slot].soulmark_storage;
    auto sit = storage.find(kMarkSideKey);
    auto lit = storage.find(kMarkSlotKey);
    if (sit == storage.end() || lit == storage.end()) {
        return -1;
    }
    const int side = any_int_or(sit->second);
    const int mslot = any_int_or(lit->second);
    if (side < 0 || side > 1 || mslot < 0 || mslot > 5) {
        return -1;
    }
    if (ctx->seerRobot[side].elfPets[mslot].hp <= 0 || ctx->is_vanished(side, mslot)) {
        return -1;
    }
    return mslot;
}

int hunt_soul_of(BattleContext* ctx, int owner) {
    auto& storage = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]].soulmark_storage;
    auto it = storage.find(kHuntSoulKey);
    return it == storage.end() ? 0 : any_int_or(it->second);
}

 
 
 
EffectResult effect_1279_reverse_then_seal(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2] > 0 ? args.int_args[2] : 1;
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->stat_reversal || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, owner) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
     
    foe_bound::counted(ctx, owner, 1279, SealKind::SEAL_ALL, counts, false);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1445_priority_tick(BattleContext* ctx, const EffectArgs& args);

EffectResult effect_1445_absorb_or_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int seal_rounds = args.int_args[2] > 0 ? args.int_args[2] : 2;
    const int prio_rounds = args.int_args[3] > 0 ? args.int_args[3] : 2;
    const int prio_bonus = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    const int moved = g_core->transfer_stat_boosts(ctx, target, owner);
    if (moved > 0) {
         
        const int start = ctx->round_effect_start_round(owner, seal_rounds,
                                                       EffectWindowKind::InRounds);
        ctx->rule_center_.grant_skill_ban(owner,  1445, target,
                                          seal_rounds, start, EffectScope::ON_STAGE);
        return EffectResult::kOk;
    }
     
    const auto& levels = ctx->ability_levels[target];
    if (prio_bonus > 0 && std::none_of(std::begin(levels),std::end(levels),[](int v){return v>0;})) {
        register_next_rounds_effect(ctx,State::BATTLE_FIRST_MOVE_RIGHT,owner,1445,prio_rounds,
                                    {owner,prio_bonus},effect_1445_priority_tick);
    }
    return EffectResult::kOk;
}

EffectResult effect_1445_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int bonus = args.int_args[1];
    if (owner < 0 || owner > 1 || bonus <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2273_priority_vs_attack(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    constexpr int kActionSelectSkill = 1;
    if (ctx->roundChoice[target][0] != kActionSelectSkill) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[target][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(target).skills.size())) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(target).skills[static_cast<std::size_t>(idx)].type
        == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (ctx->currentState == State::BATTLE_FIRST_MOVE_RIGHT) {
        ctx->ws.preemptive_level[owner] += 3;
        return EffectResult::kOk;
    }
    if (g_core && g_core->apply_anomaly && is_valid_abnormal_status_id(anomaly)
        && roll_skill_percent(*ctx, 2273, 0, owner, target, pct)) {
        g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1545_steal_shield(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ElfPet& foe = ctx->getPet(target);
    const int amount = foe.shield_bank_.total();
    if (amount <= 0) {
        return EffectResult::kOk;    
    }
    foe.shield_bank_.clear();
     
    ctx->getPet(owner).shield_bank_.add(ShieldBank::kSoulShieldPriority, amount,
                                        1545,  0);
    return EffectResult::kOk;
}

 
EffectResult effect_2198_shield_sleep(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(owner).shield_bank_.total() <= 0
        && ctx->getPet(target).shield_bank_.total() <= 0) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->apply_anomaly && is_valid_abnormal_status_id(anomaly)
        && roll_skill_percent(*ctx, 2198, 1, owner, target, pct)) {
        g_core->apply_anomaly(ctx, target, anomaly, random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_405_first_move_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        g_core->fixed_damage(ctx, target, amount);
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_721_miss_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod_attack[target] = 0.0f;    
    return EffectResult::kOk;
}

EffectResult effect_721_second_move_miss(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        return EffectResult::kOk;    
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 721, rounds,
                                {owner, target}, &effect_721_miss_tick);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2278_hunt_target_damage(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int boost_pct = args.int_args[2];
    const int hp_pct = args.int_args[3];
    const int soul_bonus = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->seerRobot[owner].elfPets[ctx->on_stage[owner]].soulmark_storage;
    auto sit = storage.find(kMarkSideKey);
    auto lit = storage.find(kMarkSlotKey);
    const bool has_soul = hunt_soul_of(ctx, owner) > 0;
    const int total_bonus = has_soul ? (boost_pct + soul_bonus) : boost_pct;
    const bool target_is_marked = [&]() {
        if (sit == storage.end() || lit == storage.end()) {
            return false;
        }
        return any_int_or(sit->second) == target
            && any_int_or(lit->second) == ctx->on_stage[target];
    }();

    if (target_is_marked) {
        if (total_bonus > 0) {
            ctx->ws.damage_add_pct[owner] += total_bonus;    
        }
        return EffectResult::kOk;
    }
     
    ctx->ws.hit_invalid_zero_damage[owner] = true;   
    const int mark_slot = marked_slot_of(ctx, owner);
    if (mark_slot >= 0 && g_core && g_core->deal_pink_damage) {
        const int mark_side = any_int_or(sit->second);
        const int mark_hp = ctx->seerRobot[mark_side].elfPets[mark_slot].hp;
        int pct = has_soul ? (hp_pct + soul_bonus) : hp_pct;
        if (pct > 0) {
            g_core->deal_pink_damage(ctx, target, mark_hp * pct / 100,
                                     DamageKind::PERCENT_VALUE, owner);
        }
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult mark_hunt_target(BattleContext* ctx, int owner, bool highest) {
    if (!ctx || owner < 0 || owner > 1 || !g_core || !g_core->restraint_multiplier) {
        return EffectResult::kOk;
    }
    const int foe = 1 - owner;
    const int her_slot = ctx->on_stage[owner];
    const int her_elem[2] = {ctx->getPet(owner).elementalAttributes[0],
                             ctx->getPet(owner).elementalAttributes[1]};
    const int current = marked_slot_of(ctx,owner);
    int best_slot = -1;
    double best_coef = highest ? -1.0 : 1e9;
    for (int slot = 0; slot < 6; ++slot) {
        const ElfPet& pet = ctx->seerRobot[foe].elfPets[slot];
        if (pet.hp <= 0 || ctx->is_vanished(foe, slot)) {
            continue;    
        }
        if (slot == ctx->on_stage[foe] || slot == current) {
            continue;    
        }
        const int foe_elem[2] = {pet.elementalAttributes[0], pet.elementalAttributes[1]};
        const double coef = g_core->restraint_multiplier(foe_elem, her_elem);
        if ((highest && coef > best_coef) || (!highest && coef < best_coef)) {
            best_coef = coef;
            best_slot = slot;
        }
    }
    if (best_slot < 0) {
        return EffectResult::kOk;
    }
    auto& storage = ctx->seerRobot[owner].elfPets[her_slot].soulmark_storage;
    storage[kMarkSideKey] = foe;
    storage[kMarkSlotKey] = best_slot;
    return EffectResult::kOk;
}

EffectResult effect_2276_mark_highest(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    return mark_hunt_target(ctx, args.int_args[0],  true);
}

EffectResult effect_2277_mark_lowest(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    return mark_hunt_target(ctx, args.int_args[0],  false);
}

}   

 
 

    SKILL_EFFECT(1445, effect_1445_absorb_or_priority);    
    SKILL_EFFECT(2273, effect_2273_priority_vs_attack);    
    SKILL_EFFECT(1545, effect_1545_steal_shield);          
    SKILL_EFFECT(2198, effect_2198_shield_sleep);          
    SKILL_EFFECT(405, effect_405_first_move_fixed);        
    SKILL_EFFECT(721, effect_721_second_move_miss);        
    SKILL_EFFECT(1279, effect_1279_reverse_then_seal);     
    SKILL_EFFECT(2278, effect_2278_hunt_target_damage);    
    SKILL_EFFECT(2276, effect_2276_mark_highest);          
    SKILL_EFFECT(2277, effect_2277_mark_lowest);           
