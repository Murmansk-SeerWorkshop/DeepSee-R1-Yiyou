 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"
#include "limited_skill.h"

#include <abnormal-system/abnormal-types.h>

namespace {

 
 
 
EffectResult j97_foe_attack_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !a.int_args || a.int_count < 7) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int chance = a.int_args[3];
    const int anomaly = a.int_args[4];
    const int kind = a.int_args[5];
    const int fallback = a.int_args[6];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (a.int_count < 11 || c->watcher_valid_id[opp] != a.int_args[7] ||
        c->watcher_valid_id[self] != a.int_args[8] || c->round_effect_valid_id[self] != a.int_args[9]
        || c->roundCount < a.int_args[10] || c->roundCount >= a.int_args[10] + a.int_args[2]) return EffectResult::kOk;
    const bool attacked = executed_skill_this_round(c, opp) && executed_skill_is_attack(c, opp);
     
    if ((c->currentState == State::BATTLE_ROUND_END) == attacked) return EffectResult::kOk;
    bool landed = false;
    if (attacked && chance > 0 && is_valid_abnormal_status_id(anomaly)
        && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, opp, anomaly, random_anomaly_duration(), self, chance, ChanceSource::Skill);
        landed = anomaly_triggered(r);
    }
    if (landed) {
        return EffectResult::kOk;
    }
     
    if (kind == 0) {
        if (g_core->break_round_effects) {
            (void)g_core->break_round_effects(c, opp);
        }
    } else {
        if (g_core->stat_drop && fallback > 0) {
            for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
                (void)g_core->stat_drop(c, opp, i, fallback, self);
            }
        }
    }
    return EffectResult::kOk;
}

 
void j97_arm_window(BattleContext* ctx, int id, int owner, const EffectArgs& args) {
    const int* p = args.int_args;
    const int opp = p[1];
    if (id == 1372) {
         
         
        limited_skill::during(ctx, owner, 1372, EventType::EVENT_SKILL_USED, p[2],
            [owner, opp, chance = p[3], anomaly = p[4]](BattleContext* c, const BattleEvent& ev) {
                if (ev.actor != opp || ev.used_attribute) return;
                for (auto st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
                    Effect e(1372, 0, opp, 1, EffectArgs({owner, opp, 1, chance, anomaly, 0, 0,
                        c->watcher_valid_id[opp], c->watcher_valid_id[owner],
                        c->round_effect_valid_id[owner], c->roundCount}), &j97_foe_attack_tick);
                    auto ce = std::make_unique<ContinuousEffect>(e, st, opp, 1, c->roundCount);
                    ce->source_id_ = 1372;
                    c->register_skill_effect(st, opp, std::move(ce));
                }
            });
        return;
    }
    const int start = ctx->round_effect_start_round(owner, p[2]);
    const std::vector<int> payload{owner, opp, p[2], p[3], p[4], 1, p[5], ctx->watcher_valid_id[opp], ctx->watcher_valid_id[owner],
        ctx->round_effect_valid_id[owner], start};
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, id, p[2], payload, &j97_foe_attack_tick);
    for (auto st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(id, 0, opp, p[2], EffectArgs(payload), &j97_foe_attack_tick);
         
         
        auto ce = std::make_unique<ContinuousEffect>(e, st, opp, -1, start);
        ce->source_id_ = id;
        ctx->register_skill_effect(st, opp, std::move(ce));
    }
}

}   

 
 
EffectResult effect_1372_foe_attack_window_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1372, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1372, args,
                     "1372 布局=[owner,target,rounds,chance,anomaly]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1372, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0, 1372, args,
                     "需要 回合/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1372, args,
                     "异常码越界（≤43）");
    j97_arm_window(ctx, 1372, owner, args);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1614_foe_attack_window_stats(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1614, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1614, args,
                     "1614 布局=[owner,target,rounds,chance,anomaly,all_down]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1614, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(args.int_args[2] > 0 && args.int_args[3] > 0 && args.int_args[5] > 0,
                     1614, args, "需要 回合/概率/降幅 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(args.int_args[4]), 1614, args,
                     "异常码越界（≤43）");
    j97_arm_window(ctx, 1614, owner, args);
    return EffectResult::kOk;
}

SKILL_EFFECT(1372, effect_1372_foe_attack_window_break)
SKILL_EFFECT(1614, effect_1614_foe_attack_window_stats)
