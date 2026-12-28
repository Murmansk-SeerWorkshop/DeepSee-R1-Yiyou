 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k92AuditBase = 990092100;    

 
 
EffectResult effect_92_phys_hit_frostbite(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 92, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 92, args,
                     "92 布局=[owner,target,回合,概率]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     92, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance > 0 && chance <= 100, 92, args,
                     "需要 回合>0 且 概率∈(0,100]");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self, ctx->roundCount,  rounds,
         false,
        [self, chance](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
            if (ev.damage_kind != static_cast<int>(DamageKind::NORMAL)) {
                return;    
            }
            const int attacker = ev.actor;
            if (attacker < 0 || attacker > 1 || attacker == self) {
                return;
            }
            if (c->ws.skill_type_view[attacker] != static_cast<int>(SkillType::Physical)) {
                return;    
            }
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, attacker, static_cast<int>(AbnormalStatusId::Frostbite),
                random_anomaly_duration(), self, chance, ChanceSource::Skill);
            const bool rolled = (r != ApplyAnomalyResult::ROLL_FAILED);
            const bool landed =
                (r == ApplyAnomalyResult::SUCCESS
                 || r == ApplyAnomalyResult::DURATION_EXTENDED
                 || r == ApplyAnomalyResult::REPLACED_EXISTING
                 || r == ApplyAnomalyResult::CONVERTED);
            c->plugin_storage[k92AuditBase + self] =
                (rolled ? 1000 : 0) + (landed ? 1 : 0);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(92, effect_92_phys_hit_frostbite)
