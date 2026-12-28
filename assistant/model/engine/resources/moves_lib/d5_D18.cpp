 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../bailuo_runtime.h"
#include "../monika_runtime.h"

#include <any>
#include <cstdio>
#include <memory>
#include <vector>

namespace {

constexpr int k820PrioBonus = 1;
constexpr int kSishGuiYinKey = 44442000;    
constexpr int k2472MulBase = 44442100;      

int storage_int(const BattleContext* ctx, int key) {
    if (!ctx) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return 0;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : 0;
}

void register_once_this_round(BattleContext* ctx, State trigger, int owner, int effect_id,
                              std::vector<int> ints, EffectFn fn) {
    Effect e(effect_id, 0, owner, 1, EffectArgs(std::move(ints)), fn);
    auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, 1, ctx->roundCount);
    ce->source_id_ = effect_id;
    ctx->register_skill_effect(trigger, owner, std::move(ce));
}

void register_after_action_bridge(BattleContext* ctx, int owner, int effect_id,
                                  std::vector<int> ints, EffectFn fn) {
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_once_this_round(ctx, st, owner, effect_id, ints, fn);
    }
}

 
EffectResult effect_726_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
     
    auto condition = [opp](BattleContext* c, int user, int, bool) {
        if (!c) {
            return false;
        }
        const int first = c->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
        return user == opp && user == first;
    };
    ctx->rule_center_.grant_seal(
         self,  -1,  726,
         opp, SealKind::SEAL_ATTACK,
         1,  1,
         false,  EffectScope::ON_STAGE,
         condition,  0);
    return EffectResult::kOk;
}

EffectResult effect_726_arm_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 726, rounds,
                                {self, opp}, &effect_726_round_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_820_prio_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int bonus = args.int_args[1];
    if (self < 0 || self > 1 || bonus == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[self] += bonus;
    return EffectResult::kOk;
}

EffectResult effect_820_undeathed_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int bonus = args.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0 || bonus <= 0) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, self, 820, rounds,
                                {self, bonus}, &effect_820_prio_window_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1843_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int threshold = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || chance < 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
    const DamageSnapshot& dmg = ctx->resolvedDamage;
    if (dmg.attackerId != self || dmg.defenderId != opp || dmg.final <= threshold) {
        return EffectResult::kOk;    
    }
    (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(),
                                        self, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

EffectResult effect_1843_damage_threshold_anomaly(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    register_after_action_bridge(ctx, self, 1843,
                                 {self, opp, args.int_args[2], args.int_args[3],
                                  args.int_args[4]},
                                 &effect_1843_after_action);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2469_refund(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->heal_amount
        || !g_core->pp_restore) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int n = args.int_args[1];
    if (self < 0 || self > 1 || n <= 0) {
        return EffectResult::kOk;
    }
    const int self_max =
        ctx->seerRobot[self].elfPets[ctx->on_stage[self]].numericalBase[NumericalPropertyIndex::HP];
    for (int i = 0; i < n; ++i) {
        (void)g_core->heal_amount(ctx, self, self_max / 4);
        (void)g_core->pp_restore(ctx, self,  1,  false);
    }
     
    if (n >= 4) {
        const int start = ctx->roundCount + 1;
        auto& rules = ctx->rule_center_;
        for (int side : {0, 1}) {
            rules.grant_switch_lock(side, 2469, side, 4, start, EffectScope::TEAM);
            rules.grant_attach_ban(side, 2469, side, RuleCenter::kAttachBanAnomaly,
                                   coverage_all(), 4, start, EffectScope::TEAM);
            rules.grant_immune(side, int(ImmunityType::HEAL_BLOCK), coverage_all(), 0,
                               4, start, 0, false, EffectScope::TEAM, -1, 0, 2469);
            for (bool attribute : {false, true})
                rules.grant_hit_invalid(side, -1, 2469, int(HitInvalidMode::kEffectsOnly),
                                        0, attribute, EffectScope::TEAM, 0, 4, start);
        }
    }
    return EffectResult::kOk;
}

EffectResult effect_2469_consume_guixiao(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int n = bailuo::kind_count(ctx, self);
    if (n <= 0) {
        return EffectResult::kOk;    
    }
    ctx->event_center_.register_watcher(EventType::EVENT_ATTACK_RESOLVED, self, ctx->roundCount, 1, false,
        [self, n](BattleContext* c, const BattleEvent& e) {
            if (e.actor != self) return;
            bailuo::lose_kinds(c, self, n);
            if (n >= 4) c->plugin_storage[kSishGuiYinKey] = c->roundCount + 5;
            effect_2469_refund(c, EffectArgs(std::vector<int>{self, n}));
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[self], 2469);
    return EffectResult::kOk;
}

 
EffectResult effect_2472_roster_bomb(BattleContext* ctx, const EffectArgs& args) {
     
    constexpr int kBase = 4;
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core
        || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int base = kBase;
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    int mult = storage_int(ctx, k2472MulBase + self);
    if (mult <= 0) {
        mult = 1;    
    }
    const int self_max =
        ctx->seerRobot[self].elfPets[ctx->on_stage[self]].numericalBase[NumericalPropertyIndex::HP];
    int dmg = base * mult;
    if (dmg > self_max) {
        dmg = self_max;    
    }
    int untouched = 0;
    const int on_stage = ctx->on_stage[opp];
    for (int slot = 0; slot < 6; ++slot) {
        ElfPet& pet = ctx->seerRobot[opp].elfPets[slot];
        if (pet.id <= 0) continue;
        if (ctx->is_vanished(opp, slot) || pet.hp <= 0) {
            ++untouched;    
            continue;
        }
        if (slot == on_stage) {
            const int before = pet.hp;
            (void)g_core->deal_pink_damage(ctx, opp, dmg, DamageKind::FIXED, self);
            if (pet.hp >= before) {
                ++untouched;    
            }
            continue;
        }
         
        if (ctx->off_field_stats_protected(opp, slot)) {
            ++untouched;
            continue;
        }
        pet.hp = pet.hp > dmg ? pet.hp - dmg : 0;    
    }
     
    for (int i = 0; i < untouched && mult <= (1 << 20); ++i) {
        mult *= 4;
    }
    ctx->plugin_storage[k2472MulBase + self] = mult;
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(726, effect_726_arm_window);
SKILL_EFFECT(820, effect_820_undeathed_bridge);
SKILL_EFFECT(1843, effect_1843_damage_threshold_anomaly);
SKILL_EFFECT(2469, effect_2469_consume_guixiao);
SKILL_EFFECT(2472, effect_2472_roster_bomb);
