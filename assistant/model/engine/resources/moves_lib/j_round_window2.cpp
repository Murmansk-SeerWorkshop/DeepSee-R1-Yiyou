 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"
#include "common.h"
#include "use_window.h"

namespace {

 
constexpr int kBase153 = 990153000;
int& dealt153(BattleContext* c, int side) {
    auto& cell = c->getPet(side).on_stage_storage[kBase153];
    auto* p = std::any_cast<std::pair<int,int>>(&cell);
    if (!p || p->first != c->roundCount) cell = std::make_pair(int(c->roundCount), 0);
    return std::any_cast<std::pair<int,int>&>(cell).second;
}

 
 
EffectResult effect_535_onhit_def_spdef_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 535, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 535, args,
                     "535 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     535, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 535, args, "需要 回合 > 0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, self, 535, limited_skill::kAttackedEvents, rounds,
        [self](BattleContext* c, const BattleEvent& ev) {
            if (!limited_skill::attacked(c, ev, self, 535)) {
                return;
            }
            (void)g_core->stat_change(c, self, 2, +1);    
            (void)g_core->stat_change(c, self, 3, +1);    
        });
    return EffectResult::kOk;
}

 
EffectResult j24_153_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int denom = args.int_args[2];
    if (owner < 0 || owner > 1 || denom <= 0) {
        return EffectResult::kOk;
    }
    const int acc = dealt153(ctx, owner);
    if (acc > 0) {
        (void)g_core->heal_amount(ctx, owner, acc / denom);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_153_dealt_heal_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 153, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 153, args,
                     "153 布局=[owner,target,回合,分母]");
    const int self = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && target >= 0 && target <= 1 && self != target,
                     153, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0, 153, args, "需要 回合/分母 > 0");
     
    limited_skill::watch(ctx, self, 153, EventType::EVENT_TAKE_DAMAGE, WatcherScope::ON_STAGE,
        rounds, [self, target, epoch=ctx->round_effect_valid_id[self]](BattleContext* c, const BattleEvent& ev) {
            if (c->round_effect_valid_id[self] != epoch) return true;
            if (ev.actor == self && ev.target == target &&
                ev.damage_kind == int(DamageKind::NORMAL) && ev.amount > 0)
                dealt153(c, self) += ev.amount;
            return false;
        });
    register_window_from_now(ctx, State::BATTLE_ROUND_END, self, 153, rounds,
                             {self, target, denom}, &j24_153_round_end_tick);
    return EffectResult::kOk;
}

 
EffectResult j24_169_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
    if (!executed_skill_this_round(ctx, owner) || !executed_skill_is_attack(ctx, owner)
        || ctx->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;
    }
    if (g_core && g_core->apply_anomaly_checked) {
        (void)g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(),
                                            owner, chance, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_169_skill_window_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 169, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 169, args,
                     "169 布局=[owner,target,回合,概率,异常码]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     169, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0, 169, args, "需要 回合/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 169, args, "需要 异常码 ∈ [0,43]");
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_window_from_now(ctx, st, owner, 169, rounds, {owner, target, chance, anomaly},
                              &j24_169_round_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(535, effect_535_onhit_def_spdef_window)
SKILL_EFFECT(153, effect_153_dealt_heal_window)
SKILL_EFFECT(169, effect_169_skill_window_anomaly)
