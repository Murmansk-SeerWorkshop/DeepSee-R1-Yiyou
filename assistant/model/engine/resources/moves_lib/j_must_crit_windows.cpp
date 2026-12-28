 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k160ArmBase = 990160000;    

 
int j55_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j55_160_round_start_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    const int key = k160ArmBase + ctx->roundCount - 1;
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end() || any_int_or(it->second) != 1) {
        return EffectResult::kOk;    
    }
    ctx->plugin_storage.erase(it);
    ctx->ws.must_crit[self] = true;
    return EffectResult::kOk;
}

 
EffectResult j55_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[self] = true;
    return EffectResult::kOk;
}

 
EffectResult j55_702_after_action_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    if (j55_bucket_acting_side(ctx) != self || !ctx->crit_happened[self]) {
        return EffectResult::kOk;    
    }
    (void)g_core->heal_amount(ctx, self, max_hp_of(ctx, self));
    return EffectResult::kOk;
}

 
 
EffectResult effect_160_miss_next_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 160, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 160, args,
                     "160 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     160, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 160, args, "需要 回合 > 0");
     
     
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, owner, ctx->roundCount, rounds,  false,
        [owner, opp](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != opp) {
                return;
            }
            const int idx = c->roundChoice[opp][1];
            const auto& skills = c->getPet(opp).skills;
            if (idx < 0 || idx >= static_cast<int>(skills.size())
                || skills[static_cast<std::size_t>(idx)].type == SkillType::Attribute) {
                return;    
            }
            c->plugin_storage[k160ArmBase + c->roundCount] = 1;
        },
        WatcherScope::TEAM);
     
     
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 160, rounds + 1,
                          {owner}, &j55_160_round_start_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_652_purge_then_crit(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 652, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 652, args,
                     "652 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     652, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 652, args, "需要 回合 > 0");
    if (!g_core || !g_core->clear_stat_boosts
        || g_core->clear_stat_boosts(ctx, opp) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 652, rounds,
                                {owner}, &j55_must_crit_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_702_crit_heal_full(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 702, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 702, args,
                     "702 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 702, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0, 702, args, "需要 回合 > 0");
     
     
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_AFTER_ACTION, self, 702, rounds,
                                {self}, &j55_702_after_action_probe);
    register_next_rounds_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION, self, 702, rounds,
                                {self}, &j55_702_after_action_probe);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(160, effect_160_miss_next_crit)
SKILL_EFFECT(652, effect_652_purge_then_crit)
SKILL_EFFECT(702, effect_702_crit_heal_full)
