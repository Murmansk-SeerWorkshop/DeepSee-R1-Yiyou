 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ratio_absorb.h"

namespace {

 
 
EffectResult effect_729_dealt_threshold_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 729, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 729, args,
                     "729 布局=[owner,target,回合,阈值,概率,异常码]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    const int chance = args.int_args[4];
    const int anomaly = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     729, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0 && chance > 0, 729, args,
                     "需要 回合/阈值/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 729, args, "需要 异常码 ∈ [0,43]");
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    const int expire = start + rounds;
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, start, expire, threshold, chance, anomaly](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId < 0 || d.defenderId > 1) {
                return;
            }
            if (!d.isRed || d.final <= threshold) {
                return;    
            }
            if (g_core && g_core->apply_anomaly_checked) {
                (void)g_core->apply_anomaly_checked(c, d.defenderId, anomaly,
                                                    random_anomaly_duration(), owner, chance,
                                                    ChanceSource::Skill);
            }
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_775_taken_threshold_heal_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 775, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 775, args,
                     "775 布局=[owner,target,回合,阈值]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int threshold = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     775, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && threshold > 0, 775, args, "需要 回合/阈值 > 0");
     
    const int start = ctx->round_effect_start_round(owner, rounds, EffectWindowKind::InRounds);
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, owner, start, rounds,  false,
        [owner, threshold](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner || ev.amount <= threshold) {
                return;    
            }
            (void)heal_max_hp_fraction(c, owner, 1);    
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
EffectResult drain_after_attack(BattleContext* ctx, const EffectArgs& args) {
    const int owner = args.int_args[0], target = args.int_args[1];
    const auto& d = ctx->resolvedDamage;
    if (d.attackerId == owner && d.defenderId == target && d.isRed && d.final > args.int_args[2])
        ratio_absorb::apply(ctx, owner, target, args.int_args[3]);
    return EffectResult::kOk;
}

EffectResult effect_1088_dealt_threshold_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1088, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1088, args,
                     "1088 布局=[owner,target,阈值,分母]");
    const int owner = args.int_args[0];
    const int threshold = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1088, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && denom > 0, 1088, args, "需要 阈值/分母 > 0");
     
    const State trigger = ctx->is_second_mover(owner)
        ? State::BATTLE_SECOND_AFTER_ACTION : State::BATTLE_FIRST_AFTER_ACTION;
    Effect e(1088, 0, owner, 1, EffectArgs({owner, args.int_args[1], threshold, denom}),
             &drain_after_attack);
    auto node = std::make_unique<ContinuousEffect>(e, trigger, owner, 1, ctx->roundCount);
    node->source_id_ = 1088;
    ctx->register_skill_effect(trigger, owner, std::move(node));
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(729, effect_729_dealt_threshold_anomaly)
SKILL_EFFECT(775, effect_775_taken_threshold_heal_full)
SKILL_EFFECT(1088, effect_1088_dealt_threshold_drain)
