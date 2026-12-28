#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kGateBase = 991143000;    
constexpr int kTickBase = 991143100;    
constexpr int kMaskBase = 991143200;    

 
constexpr int kPool[4] = {
    static_cast<int>(AbnormalStatusId::Burn),         
    static_cast<int>(AbnormalStatusId::Frostbite),    
    static_cast<int>(AbnormalStatusId::Icebound),     
    static_cast<int>(AbnormalStatusId::Incinerate),   
};

 
 
EffectResult j273_1143_window_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    if (!executed_skill_this_round(ctx, self)) {
        return EffectResult::kOk;    
    }
    int idx[4] = {0, 1, 2, 3};
    const int n = std::min(std::max(count, 0), 4);
    int mask = 0;
    for (int i = 0; i < n; ++i) {
        const int j = choose_skill_range(*ctx, 1143, 0, self, opp, i, 3, ChanceSingleton::SkipDraw);
        std::swap(idx[i], idx[j]);
        const int code = kPool[idx[i]];
        mask |= 1 << idx[i];
        (void)g_core->apply_anomaly_checked(ctx, opp, code, random_anomaly_duration(),
                                            self, 100, ChanceSource::Skill);
    }
    const int prev_ticks = any_int_or(ctx->plugin_storage[kTickBase + self]);
    ctx->plugin_storage[kTickBase + self] = prev_ticks + 1;
    ctx->plugin_storage[kMaskBase + self] = mask;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1143_anomaly_gate_fixed_window(BattleContext* ctx,
                                                   const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1143, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1143, args,
                     "1143 布局=[owner,target,固伤,回合,种数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int fixed = args.int_args[2];
    const int rounds = args.int_args[3];
    const int count = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1143, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(fixed >= 0, 1143, args, "固伤不能为负");
    EFFECT_ARG_GUARD(rounds > 0, 1143, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(count >= 0, 1143, args, "种数不能为负");

    if (ctx->has_any_active_abnormal_status(opp)) {
        ctx->plugin_storage[kGateBase + self] = 1;
        if (fixed > 0 && g_core && g_core->fixed_damage) {
            (void)g_core->fixed_damage(ctx, opp, fixed);
        }
        return EffectResult::kOk;    
    }

    ctx->plugin_storage[kGateBase + self] = 0;
    const std::vector<int> payload{self, opp, count};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self, 1143, rounds, payload, &j273_1143_window_tick);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1143, effect_1143_anomaly_gate_fixed_window)
