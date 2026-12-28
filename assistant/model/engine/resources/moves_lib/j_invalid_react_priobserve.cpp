 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include "counted_damage.h"

namespace {
constexpr int kCharges1794 = counted_damage::key(1794);

EffectResult effect_1794_invalid_react(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx && args.int_args && args.int_count >= 5, 1794, args,
                     "需要 owner,target,回复分母,次数,减伤百分比");
    const int owner = args.int_args[0], denom = args.int_args[2];
    const int count = args.int_args[3], pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && denom > 0 && count > 0 && pct > 0,
                     1794, args, "侧位或回复减伤参数错误");
    g_core->heal_amount(ctx, owner, max_hp_of(ctx, owner) / denom);
    counted_damage::reduce<1794>(ctx, owner, count, pct);
    return EffectResult::kOk;
}

 
EffectResult j108_557_pri_observe_tick(BattleContext* c, const EffectArgs& args) {
    if (!c || !g_core || !g_core->apply_anomaly_checked || !args.int_args
        || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return EffectResult::kOk;
    }
     
    const int idx = c->roundChoice[opp][1];
    const auto& skills = c->getPet(opp).skills;
    if (idx < 0 || idx >= static_cast<int>(skills.size())
        || skills[static_cast<std::size_t>(idx)].priority <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_557_pri_observe_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 557, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 557, args,
                     "557 布局=[owner,target,回合,概率,异常码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     557, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0, 557, args, "需要 回合/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 557, args,
                     "需要 异常码 ∈ [0,43]");
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 557, rounds,
                          {owner, opp, rounds, chance, anomaly},
                          &j108_557_pri_observe_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1794, effect_1794_invalid_react)
STATE_DISPLAY_FN(kCharges1794, "神钢扶摇减伤剩余次数", counted_damage::display)
SKILL_EFFECT(557, effect_557_pri_observe_anomaly)
