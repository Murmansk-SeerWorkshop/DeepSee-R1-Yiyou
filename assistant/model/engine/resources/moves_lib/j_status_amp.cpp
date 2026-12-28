 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <abnormal-system/abnormal-types.h>

#include <vector>

namespace {

 
EffectResult effect_97_frozen_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 97, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 97, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    if (!g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 97, args,
                     "owner/target 越界");
    if (!g_core->has_active_anomaly(ctx, opp,
                                    static_cast<int>(AbnormalStatusId::Frostbite))) {
        return EffectResult::kOk;
    }
    const int view = ctx->ws.skill_power_view[self];
    if (view > 0) {
        ctx->ws.skill_power_view[self] = view * 2;    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_500_fear_damage_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 500, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 500, args,
                     "args_num=0：bind_participants 仍应带 [owner,target]");
    if (!g_core || !g_core->has_active_anomaly) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1, 500, args,
                     "owner/target 越界");
    if (!g_core->has_active_anomaly(ctx, opp,
                                    static_cast<int>(AbnormalStatusId::Fear))) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, self, 100);
    return EffectResult::kOk;
}

int j23_bucket_acting_side(const BattleContext* ctx) {
    if (!ctx) {
        return -1;
    }
    const int first = ctx->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
    switch (ctx->currentState) {
        case State::BATTLE_FIRST_AFTER_ACTION:
        case State::BATTLE_FIRST_ACTION_END:
            return first;
        case State::BATTLE_SECOND_AFTER_ACTION:
        case State::BATTLE_SECOND_ACTION_END:
            return 1 - first;
        default:
            return -1;
    }
}

 
EffectResult j23_36_kill_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->force_hp_to_zero || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int pct = a.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (j23_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
     
    if (c->ws.skill_exec_result[self] != SkillExecResult::HIT) {
        return EffectResult::kOk;
    }
    if (c->getPet(opp).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (roll_skill_percent(*c, 36, 0, self, opp, pct)) {
        (void)g_core->force_hp_to_zero(c, opp, self);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_36_hit_chance_kill(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 36, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 36, args,
                     "布局=[owner,target,pct]");
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 36, args, "owner 越界");
    EFFECT_ARG_GUARD(pct > 0, 36, args, "需要 pct>0");
     
     
     
    const std::vector<int> payload{self, 1 - self, pct};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(36, 0, self, -1, EffectArgs(payload), &j23_36_kill_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 36;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(97, effect_97_frozen_power_double)
SKILL_EFFECT(500, effect_500_fear_damage_double)
SKILL_EFFECT(36, effect_36_hit_chance_kill)
