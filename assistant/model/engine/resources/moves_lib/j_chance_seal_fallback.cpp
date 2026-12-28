 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "counted_damage.h"

#include <memory>

namespace {

constexpr int kAudit1458Seal = 991458200;    
constexpr int kAudit1458Anom = 991458300;    
constexpr int kAudit1622Arm = 991622200;     

bool anomaly_landed(ApplyAnomalyResult r) {
    switch (r) {
        case ApplyAnomalyResult::SUCCESS:
        case ApplyAnomalyResult::REPLACED_EXISTING:
        case ApplyAnomalyResult::DURATION_EXTENDED:
        case ApplyAnomalyResult::CONVERTED:
            return true;
        default:
            return false;
    }
}

 
bool j271_try_seal(BattleContext* ctx, int rule_id, int self, int opp, int chance) {
    if (!roll_skill_percent(*ctx, rule_id, 0, self, opp, chance)) {
        return false;
    }
    if (g_core && g_core->seal_skill) {
        (void)g_core->seal_skill(ctx,  self,  opp,  1458,
                                  true,  false,  0,
                                  1,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
    }
    return true;
}

 
void j271_1458_round(BattleContext* ctx, int self, int opp, int p1, int p2, int anomaly) {
    const bool sealed = j271_try_seal(ctx, 1458, self, opp, p1);
    ctx->plugin_storage[kAudit1458Seal + self] = sealed ? 1 : 0;
    if (sealed) {
        ctx->plugin_storage[kAudit1458Anom + self] = 0;
        return;
    }
    if (p2 <= 0 || !g_core || !g_core->apply_anomaly_checked) {
        ctx->plugin_storage[kAudit1458Anom + self] = 0;
        return;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, opp, anomaly, random_anomaly_duration(), self, p2, ChanceSource::Skill);
    ctx->plugin_storage[kAudit1458Anom + self] = anomaly_landed(r) ? 1 : 0;
}

EffectResult j271_1458_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    j271_1458_round(ctx, args.int_args[0], args.int_args[1], args.int_args[2],
                    args.int_args[3], args.int_args[4]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1458_chance_seal_or_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1458, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1458, args,
                     "1458 布局=[owner,target,rounds,p1,p2,异常]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int p1 = args.int_args[3];
    const int p2 = args.int_args[4];
    const int anomaly = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1458,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && p1 >= 0 && p1 <= 100 && p2 >= 0 && p2 <= 100, 1458,
                     args, "需要 回合>0、概率∈[0,100]");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1458, args, "异常码越界");
    j271_1458_round(ctx, self, opp, p1, p2, anomaly);    
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1458, rounds - 1,
                                    {self, opp, p1, p2, anomaly}, &j271_1458_tick);
    }
    return EffectResult::kOk;
}

 
void j271_1622_round(BattleContext* ctx, int self, int opp, int p1, int times, int pct) {
    const bool sealed = j271_try_seal(ctx, 1622, self, opp, p1);
    ctx->plugin_storage[kAudit1622Arm + self] = sealed ? 0 : 1;
    if (sealed) {
        return;
    }
    if (times <= 0 || pct <= 0) {
        return;
    }
    counted_damage::reduce<1622>(ctx, self, times, pct);
}

EffectResult j271_1622_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    j271_1622_round(ctx, args.int_args[0], args.int_args[1], args.int_args[2],
                    args.int_args[3], args.int_args[4]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1622_chance_seal_or_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1622, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1622, args,
                     "1622 布局=[owner,target,rounds,p1,times,pct]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int p1 = args.int_args[3];
    const int times = args.int_args[4];
    const int pct = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1622,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && p1 >= 0 && p1 <= 100 && times >= 0 && pct >= 0, 1622,
                     args, "需要 回合>0、概率∈[0,100]");
    j271_1622_round(ctx, self, opp, p1, times, pct);    
    if (rounds > 1) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self, 1622, rounds - 1,
                                    {self, opp, p1, times, pct}, &j271_1622_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1458, effect_1458_chance_seal_or_anomaly)
SKILL_EFFECT(1622, effect_1622_chance_seal_or_reduce)

namespace { constexpr int kCharges1622 = counted_damage::key(1622); }
STATE_DISPLAY_FN(kCharges1622, "封属未触发减伤剩余次数", counted_damage::display)
