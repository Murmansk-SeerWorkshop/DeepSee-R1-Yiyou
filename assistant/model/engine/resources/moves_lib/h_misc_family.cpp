#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int kSemanticToSlot[6] = {0, 2, 1, 3, 4, 5};

 
 
EffectResult effect_491_damage_down_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 491, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 491, args,
                     "491 布局=[owner,target,rounds,pct]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 491, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 491, args, "需要 rounds>0 且 pct>0");
    const int start = ctx->round_effect_start_round(self, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_PCT, self, DamageEffectCategory::MITIGATE,
        [self, start, expire, pct](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != self) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            DamageSnapshot& d = c->resolvedDamage;
            if (d.defenderId != self || !d.isRed || d.final <= 0) {
                return;    
            }
            d.reduce_general(pct);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_446_random_three_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 446, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 446, args,
                     "446 布局=[owner,target]");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 446, args, "owner 越界");
    EFFECT_ARG_GUARD(g_core && g_core->stat_change != nullptr, 446, args,
                     "需要 stat_change 原语");
    int slots[6] = {0, 1, 2, 3, 4, 5};
    for (int i = 0; i < 3; ++i) {
        const int j = choose_skill_range(*ctx, 446, 0, owner, owner, i, 5);
        const int tmp = slots[i];
        slots[i] = slots[j];
        slots[j] = tmp;
        (void)g_core->stat_change(ctx, owner, slots[i], 1);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_anomaly_drain_window(BattleContext* ctx, const EffectArgs& args, int effect_id) {
    EFFECT_ARG_GUARD(ctx != nullptr, effect_id, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, effect_id, args,
                     "布局=[owner,target,anomaly,denom]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, effect_id,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0 && is_valid_abnormal_status_id(anomaly), effect_id, args,
                     "需要 denom>0 且 {0}=合法异常码");
    if (!g_core || !g_core->heal_amount || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount,  1,
         false,
        [self, opp, anomaly, denom, effect_id](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->heal_amount || !g_core->has_active_anomaly) {
                return;
            }
             
            if (ev.actor != self || ev.target != opp || ev.amount <= 0
                || ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;
            }
            if (!g_core->has_active_anomaly(c, opp, anomaly)) {
                return;    
            }
            const int heal = denom == 1 ? ev.amount : ev.amount / denom;
            if (heal > 0) {
                (void)g_core->heal_amount(c, self, heal);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

EffectResult effect_472_anomaly_drain(BattleContext* ctx, const EffectArgs& args) {
     
    EFFECT_ARG_GUARD(ctx != nullptr, 472, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 472, args,
                     "472 布局=[owner,target,anomaly]");
    std::vector<int> ints(args.int_args, args.int_args + args.int_count);
    if (args.int_count < 4) {
        ints.push_back(1);    
    }
    return effect_anomaly_drain_window(ctx, EffectArgs(ints), 472);
}

EffectResult effect_154_anomaly_drain(BattleContext* ctx, const EffectArgs& args) {
     
    return effect_anomaly_drain_window(ctx, args, 154);
}

 
 
 
EffectResult effect_555_crit_anomaly_immune(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 555, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 555, args,
                     "555 布局=[owner,target,rounds]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 555, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 555, args, "需要 rounds>0");
    if (!ctx->crit_happened[owner]) {
        return EffectResult::kOk;    
    }
     
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),
                         0,  rounds,
                         0,  false, EffectScope::ON_STAGE,
                         0,  555,
                         ImmunityTier::Ancient);
    return EffectResult::kOk;
}

 
 
EffectResult effect_516_low_hp_double_boost(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 516, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 9, 516, args,
                     "516 布局=[owner,target,六槽旗标(语义序),denom]");
    const int owner = args.int_args[0];
    const int denom = args.int_args[8];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 516, args, "owner 越界");
    EFFECT_ARG_GUARD(denom > 0, 516, args, "需要 分母>0");
    EFFECT_ARG_GUARD(g_core && g_core->stat_change != nullptr, 516, args,
                     "需要 stat_change 原语");
     
     
     
    const bool low_hp = 1LL * ctx->getPet(owner).hp * denom < max_hp_of(ctx, owner);
    for (int i = 0; i < 6; ++i) {
        const int flag = args.int_args[2 + i];
        if (flag > 0) {
            (void)g_core->stat_change(ctx, owner, kSemanticToSlot[i], flag * (low_hp ? 2 : 1));
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(491, effect_491_damage_down_window)
SKILL_EFFECT(446, effect_446_random_three_up)
SKILL_EFFECT(472, effect_472_anomaly_drain)
SKILL_EFFECT(154, effect_154_anomaly_drain)
SKILL_EFFECT(555, effect_555_crit_anomaly_immune)
SKILL_EFFECT(516, effect_516_low_hp_double_boost)
