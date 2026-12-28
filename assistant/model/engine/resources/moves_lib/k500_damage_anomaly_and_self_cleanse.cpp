 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_d43d5761_carrier.h"

#include <memory>

namespace {
 
EffectResult fallback_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8 || !g_core
        || !g_core->apply_anomaly_checked) return EffectResult::kOk;
    const int owner = args.int_args[6];
    const int armed_round = args.int_args[7];
    if (owner < 0 || owner > 1 || ctx->roundCount <= armed_round
        || ctx->getPet(owner).hp <= 0) return EffectResult::kOk;
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, 1 - owner, args.int_args[5],
                                      random_anomaly_duration(), owner, args.int_args[4],
                                      ChanceSource::Skill);
    return EffectResult::kOk;
}

EffectResult remove_damage_watch(BattleContext* ctx, const EffectArgs& args) {
    if (ctx && args.int_args && args.int_count >= 1) {
        ctx->event_center_.remove_watcher(args.int_args[0]);
    }
    return EffectResult::kOk;
}

EffectResult effect_1074_damage_anomaly_fallback(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1074, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args && args.int_count >= 8, 1074, args,
                     "1074布局=[owner,target,阈值,概率,异常码,回合,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner < 2 && target == 1 - owner, 1074, args,
                     "需要对向双方");
    const std::vector<int> params(args.int_args + 2, args.int_args + 8);
    EFFECT_ARG_GUARD(params[0] >= 0 && params[1] >= 0 && params[1] <= 100
                         && params[3] > 0 && params[4] >= 0 && params[4] <= 100,
                     1074, args, "阈值非负、概率0..100、回合为正");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(params[2])
                         && is_valid_abnormal_status_id(params[5]),
                     1074, args, "需要有效异常码");
    if (!g_core || !g_core->apply_anomaly_checked || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;
    }
    const int round = ctx->roundCount;
    const int seq = ctx->skill_use_seq[owner];
    const auto watch_id = std::make_shared<int>(0);
    *watch_id = ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, round,  1,  false,
        [owner, target, params, round, seq, watch_id](BattleContext* c, const BattleEvent& ev) {
            if (!c || c->roundCount != round || c->skill_use_seq[owner] != seq) return;
            if (ev.actor != owner || ev.target != target) return;
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) return;
            if (ev.state != static_cast<int>(State::BATTLE_FIRST_ATTACK_DAMAGE)
                && ev.state != static_cast<int>(State::BATTLE_SECOND_ATTACK_DAMAGE)) return;
            c->event_center_.remove_watcher(*watch_id);
            if (c->getPet(owner).hp <= 0) return;
            if (ev.amount > params[0] && anomaly_triggered(g_core->apply_anomaly_checked(
                    c, target, params[2], random_anomaly_duration(), owner, params[1],
                    ChanceSource::Skill))) return;
            std::vector<int> payload = params;
            payload.push_back(owner);
            payload.push_back(round);
            for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
                register_next_rounds_effect(c, st, owner, 1074, params[3], payload, &fallback_tick);
            }
        }, WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner]);

    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect cleanup(1074, 0, owner,  0,
                       EffectArgs(std::vector<int>{*watch_id}), &remove_damage_watch);
        auto ce = std::make_unique<ContinuousEffect>(cleanup, st, owner, 1, round);
        ce->source_id_ = 0;   
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

EffectResult effect_2181_self_cleanse(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2181, args, "需要ctx");
    EFFECT_ARG_GUARD(args.int_args && args.int_count >= 2, 2181, args,
                     "2181布局=[owner,target]，官方零参");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner < 2 && args.int_args[1] == 1 - owner, 2181, args,
                     "需要对向双方");
    if (g_core && g_core->dispel_active_anomalies) {
        (void)g_core->dispel_active_anomalies(ctx, owner);
    }
    return EffectResult::kOk;
}
}   

SKILL_EFFECT(1074, effect_1074_damage_anomaly_fallback)
SKILL_EFFECT(2181, effect_2181_self_cleanse)
