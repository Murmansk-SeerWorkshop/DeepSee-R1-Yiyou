 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
EffectResult j62_1023_dodge_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int dodge_pct = args.int_args[1];
    if (self < 0 || self > 1 || dodge_pct <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.dodge_rate[self] = dodge_pct / 100.0f;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1023_dodge_heal_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1023, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1023, args,
                     "1023 布局=[owner,target,回合,闪避%,分母]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int dodge_pct = args.int_args[3];
    const int heal_denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     1023, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && dodge_pct > 0 && heal_denom > 0, 1023, args,
                     "需要 回合/闪避%/分母 > 0");
     
    ctx->ws.dodge_rate[self] = dodge_pct / 100.0f;
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 1023, rounds,
                          {self, dodge_pct}, &j62_1023_dodge_tick);
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, self, ctx->roundCount, rounds,  false,
        [self, opp, heal_denom](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp || !g_core || !g_core->heal_amount) {
                return;
            }
            const int idx = c->roundChoice[opp][1];
            const auto& skills = c->getPet(opp).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;    
            }
            (void)heal_max_hp_fraction(c, self, heal_denom);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
EffectResult effect_914_status_seal_all(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 914, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 914, args,
                     "914 布局=[owner,target,状态码,回合,概率]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int status = args.int_args[2];
    const int rounds = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     914, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && pct > 0, 914, args, "需要 回合/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(status), 914, args,
                     "需要 状态码 ∈ [0,43]");
     
    if (!g_core || !g_core->has_active_anomaly
        || !g_core->has_active_anomaly(ctx, opp, status)) {
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*ctx, 914, 0, owner, opp, pct)) {
        return EffectResult::kOk;    
    }
    ctx->grant_skill_invalid(owner, opp,  -1,  914,
                             SealKind::SEAL_ALL,  0,  rounds,
                              false, EffectScope::ON_STAGE);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1023, effect_1023_dodge_heal_window)
SKILL_EFFECT(914, effect_914_status_seal_all)
