 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kFlagAnyBase = 991031100;     
constexpr int kGateAuditBase = 991031200;   
constexpr int kFlagAuditBase = 991031201;   

bool j297_hit_flag(const BattleContext* ctx, int side) {
    const auto it = ctx->plugin_storage.find(
        static_cast<unsigned long long>(kFlagAnyBase + ctx->roundCount * 2 + side));
    return it != ctx->plugin_storage.end() && std::any_cast<int>(it->second) != 0;
}

void j297_set_storage(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
void j297_arm_flag_watcher(BattleContext* ctx, int self) {
    ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE, self,  0,  9999,  false,
        [self](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;
            }
            c->plugin_storage[static_cast<unsigned long long>(
                kFlagAnyBase + c->roundCount * 2 + self)] = 1;
        },
        WatcherScope::TEAM);
}

 
 
EffectResult j297_1031_settle(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int arm_round = args.int_args[3];
    if (arm_round != ctx->roundCount) {
        return EffectResult::kOk;    
    }
    const bool hit = j297_hit_flag(ctx, self);
    j297_set_storage(ctx, kFlagAuditBase + self, hit ? 1 : 0);
    if (hit) {
        j297_set_storage(ctx, kGateAuditBase + self, 0);
        return EffectResult::kOk;    
    }
    if (!g_core || !g_core->seal_skill || rounds <= 0) {
        j297_set_storage(ctx, kGateAuditBase + self, 0);
        return EffectResult::kOk;
    }
    ctx->grant_skill_invalid(self, opp, ctx->on_stage[self], 1031, SealKind::SEAL_ATTRIBUTE,
                             0, rounds, true, EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
    j297_set_storage(ctx, kGateAuditBase + self, 1);
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_1031_untouched_seal_attr(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1031, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1031, args,
                     "1031 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && opp != self, 1031,
                     args, "需要 owner/target ∈ {0,1}");
    j297_arm_flag_watcher(ctx, self);
    const std::vector<int> payload{self, opp, rounds, ctx->roundCount};
    (void)register_round_effect(ctx, State::BATTLE_OLD_ROUND_END_1, self, 1031,
                                 1, payload, &j297_1031_settle);
    return EffectResult::kOk;
}

SKILL_EFFECT(1031, effect_1031_untouched_seal_attr)
