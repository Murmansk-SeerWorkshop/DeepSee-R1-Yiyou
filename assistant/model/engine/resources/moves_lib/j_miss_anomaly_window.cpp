 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kAuditBase = 991466200;    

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

 
 
EffectResult effect_1466_miss_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1466, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1466, args,
                     "1466 布局=[owner,target,回合,概率,异常]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1466,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1466, args, "需要 回合 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1466, args,
                     "异常码越界（≤43）");

    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, self, ctx->roundCount, rounds,  false,
        [self, opp, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
             
            const int idx = c->roundChoice[opp][1];
            const auto& skills = c->getPet(opp).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;
            }
            if (!roll_skill_percent(*c, 1466, 0, self, opp, chance)) {
                return;    
            }
            const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
                c, opp, anomaly, random_anomaly_duration(), self,  100,
                ChanceSource::Skill);
            if (anomaly_landed(r)) {
                const auto it = c->plugin_storage.find(kAuditBase + self);
                const int before = it == c->plugin_storage.end()
                                       ? 0
                                       : any_int_or(it->second, 0);
                c->plugin_storage[kAuditBase + self] = before + 1;
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1466, effect_1466_miss_anomaly_window)
