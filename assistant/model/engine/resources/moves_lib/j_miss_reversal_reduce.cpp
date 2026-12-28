 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kJ152FlagBase = 990177000;    

 
EffectResult j152_177_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int denom = args.int_args[1];
    if (self < 0 || self > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int key = kJ152FlagBase + self;
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second) != 1) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.erase(it);
    (void)heal_max_hp_fraction(ctx, self, denom);
    return EffectResult::kOk;
}

 
EffectResult j152_961_round_start_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(self, ImmunityType::DAMAGE, ~0ULL,
                         0,  1,
                         961,  false,
                        EffectScope::ON_STAGE,  0,  961);
    return EffectResult::kOk;
}

 
void j152_522_reduce(BattleContext* c, int self, int amount, int start, int expire) {
    if (c->roundCount < start || c->roundCount >= expire) {
        return;    
    }
    DamageSnapshot& damage = c->resolvedDamage;
    if (damage.defenderId != self || !damage.isRed || damage.final <= 0) {
        return;    
    }
    if (!g_core || !g_core->has_active_anomaly) {
        return;
    }
    for (int id = 0; id <= kOfficialAbnormalStatusMaxId; ++id) {
        if (g_core->has_active_anomaly(c, self, id)) {
            damage.final = std::max(0, damage.final - amount);
            return;
        }
    }
}

}   

 
 
EffectResult effect_177_miss_heal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 177, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 177, args,
                     "177 布局=[owner,target,回合,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 177, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 177, args, "需要 回合/分母 > 0");
    if (!g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, self, ctx->roundCount, rounds,  false,
        [self, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp) {
                return;
            }
            const int idx = c->roundChoice[opp][1];
            const auto& skills = c->getPet(opp).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;    
            }
            c->plugin_storage[kJ152FlagBase + self] = 1;
        },
        WatcherScope::TEAM);
     
    register_round_effect(ctx, State::BATTLE_ROUND_END, self, 177, rounds,
                          {self, denom}, &j152_177_round_end_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_961_reversal_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 961, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 961, args,
                     "961 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     961, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 961, args, "需要 回合 > 0");
    if (!g_core || !g_core->stat_reversal) {
        return EffectResult::kOk;
    }
    if (g_core->stat_reversal(ctx, self) != StatReversalResult::REVERSED) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 961, rounds,
                                {self}, &j152_961_round_start_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_522_anomaly_reduce_flat(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 522, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 522, args,
                     "522 布局=[owner,target,回合,点数]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     522, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 522, args, "需要 回合/点数 > 0");
    const int start = ctx->roundCount;
    const int expire = start + rounds;    
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, self, DamageEffectCategory::MITIGATE,
        [self, amount, start, expire](BattleContext* c, int owner) {
            if (!c || owner != self) {
                return;
            }
            j152_522_reduce(c, self, amount, start, expire);
        });
    return EffectResult::kOk;
}

SKILL_EFFECT(177, effect_177_miss_heal)
SKILL_EFFECT(961, effect_961_reversal_immune)
SKILL_EFFECT(522, effect_522_anomaly_reduce_flat)
