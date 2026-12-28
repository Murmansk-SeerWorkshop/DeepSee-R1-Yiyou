 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1203CounterBase = 990120300;    
constexpr int k1203ProbeArmBase = 990120310;   

int j133_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
EffectResult j133_1203_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int prio = a.int_args[2];
    if (self < 0 || self > 1 || prio <= 0) {
        return EffectResult::kOk;
    }
    const int key = k1203CounterBase + self;
    if (j133_stor(c, key) <= 0) {
        return EffectResult::kOk;    
    }
    c->plugin_storage[key] = j133_stor(c, key) - 1;
    c->ws.preemptive_level[self] += prio;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1026_opp_prio_down(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1026, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1026, args,
                     "1026 布局=[owner,target,回合,降幅]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1026, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && down > 0, 1026, args, "需要 回合/降幅 > 0");
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, opp, 1026, rounds,
                                {opp, 1 - opp, -down},
                                &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
 
EffectResult effect_635_drain_then_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 635, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 635, args,
                     "635 布局=[owner,target,先制]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int prio = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     635, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(prio > 0, 635, args, "需要 先制 > 0");
    if (!g_core || !g_core->transfer_stat_boosts) {
        return EffectResult::kOk;
    }
    if (g_core->transfer_stat_boosts(ctx,  opp,  owner) <= 0) {
        return EffectResult::kOk;    
    }
    register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 635,
                                 1, {owner, 1 - owner, prio},
                                &effect_move_right_priority_bonus);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1203_lowdmg_prio_counts(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1203, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1203, args,
                     "1203 布局=[owner,target,阈值,次数,先制]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int count = args.int_args[3];
    const int prio = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1203, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && count > 0 && prio > 0, 1203, args,
                     "需要 阈值/次数/先制 > 0");
    const int counter_key = k1203CounterBase + owner;
    const int arm_key = k1203ProbeArmBase + owner;
     
     
     
    const int seq_at_arm = ctx->skill_use_seq[owner];
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, count, counter_key, seq_at_arm](BattleContext* c,
                                                                   int bucket_owner) {
            if (!c || bucket_owner != owner) {
                return;
            }
            if (c->skill_use_seq[owner] != seq_at_arm) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.final <= 0) {
                return;    
            }
            if (d.final >= threshold) {
                return;    
            }
            c->plugin_storage[counter_key] = j133_stor(c, counter_key) + count;
        });
     
    if (j133_stor(ctx, arm_key) == 0) {
        ctx->plugin_storage[arm_key] = 1;
        register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1203,
                                     99, {owner, 1 - owner, prio},
                                    &j133_1203_probe);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1026, effect_1026_opp_prio_down)
SKILL_EFFECT(635, effect_635_drain_then_prio)
SKILL_EFFECT(1203, effect_1203_lowdmg_prio_counts)
