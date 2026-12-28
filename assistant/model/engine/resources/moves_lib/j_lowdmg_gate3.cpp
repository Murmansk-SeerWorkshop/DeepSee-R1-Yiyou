 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int k1050TargetBase = 990105000;    
constexpr int k1050CountBase  = 990105010;    
constexpr int k1050ArmRoundBase = 990105020;  
constexpr int k1050ProbeArmBase = 990105030;  
 
 
constexpr int k1050TickNodeId = 990105001;

int j151_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
int j151_bucket_acting_side(const BattleContext* ctx) {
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

 
 
EffectResult effect_949_lowdmg_fullheal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 949, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 949, args,
                     "949 布局=[owner,target,阈值]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     949, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0, 949, args, "需要 阈值 > 0");
    const int seq_at_arm = ctx->skill_use_seq[owner];    
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, seq_at_arm](BattleContext* c, int bucket_owner) {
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
            heal_max_hp_fraction(c, owner, 1);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1041_lowdmg_seal(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1041, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1041, args,
                     "1041 布局=[owner,target,阈值,次数]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int threshold = args.int_args[2];
    const int count = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1041, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(threshold > 0 && count > 0, 1041, args, "需要 阈值/次数 > 0");
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    const int seq_at_arm = ctx->skill_use_seq[owner];    
    ctx->register_damage_effect(
        DamagePhase::DETECT, owner, DamageEffectCategory::DETECT,
        [owner, target, threshold, count, seq_at_arm](BattleContext* c, int bucket_owner) {
            if (!c || bucket_owner != owner || !g_core || !g_core->seal_skill) {
                return;
            }
            if (c->skill_use_seq[owner] != seq_at_arm) {
                return;    
            }
            const DamageSnapshot& d = c->resolvedDamage;
             
            if (d.attackerId != owner || d.defenderId != target || !d.isRed || d.isDirect) {
                return;
            }
            if (d.final >= threshold) {
                return;
            }
             
            (void)g_core->seal_skill(c,  owner,  target,
                                      1041,  false,
                                      true,  count,
                                      0,  true,
                                      -1, EffectScope::ON_STAGE,
                                      false,  100,
                                      false);
        });
    return EffectResult::kOk;
}

 
EffectResult j151_1050_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->apply_anomaly_checked || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int opp = a.int_args[1];
    const int chance = a.int_args[2];
    const int anomaly = a.int_args[3];
    if (self < 0 || self > 1 || opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    if (j151_bucket_acting_side(c) != self) {
        return EffectResult::kOk;    
    }
    const int target_key = k1050TargetBase + self;
    const int count_key = k1050CountBase + self;
    const int arm_key = k1050ArmRoundBase + self;
    const int target = j151_stor(c, target_key);
    if (target <= 0 || c->roundCount <= j151_stor(c, arm_key)) {
        return EffectResult::kOk;    
    }
    if (!executed_skill_this_round(c, self)) {
        return EffectResult::kOk;    
    }
    const int done = j151_stor(c, count_key) + 1;
    c->plugin_storage[count_key] = done;
    if (done < target) {
        return EffectResult::kOk;    
    }
     
    c->plugin_storage[target_key] = 0;
    c->plugin_storage[count_key] = 0;
    if (is_valid_abnormal_status_id(anomaly)) {
        (void)g_core->apply_anomaly_checked(c, opp, anomaly, random_anomaly_duration(),
                                            self, chance, ChanceSource::Skill);
    }
    return EffectResult::kOk;
}

 
EffectResult j151_1050_arm_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 4) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    const int target_count = a.int_args[2];
    if (self < 0 || self > 1 || target_count <= 0) {
        return EffectResult::kOk;
    }
    if (j151_bucket_acting_side(c) != self) {
        return EffectResult::kOk;
    }
    if (c->getPet(1 - self).hp <= 0) {
        return EffectResult::kOk;    
    }
    c->plugin_storage[k1050TargetBase + self] = target_count;
    c->plugin_storage[k1050CountBase + self] = 0;
    c->plugin_storage[k1050ArmRoundBase + self] = c->roundCount;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1050_nodefeat_counted_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1050, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1050, args,
                     "1050 布局=[owner,target,次数,概率,异常码]");
    const int owner = args.int_args[0];
    const int count = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && args.int_args[1] >= 0 && args.int_args[1] <= 1,
                     1050, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(count > 0 && chance > 0, 1050, args, "需要 次数/概率 > 0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1050, args,
                     "需要 异常码 ∈ [0,43]");
     
    const std::vector<int> arm_payload(args.int_args, args.int_args + args.int_count);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1050, 0, owner, -1, EffectArgs(arm_payload), &j151_1050_arm_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1050;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
     
    const int probe_arm_key = k1050ProbeArmBase + owner;
    if (j151_stor(ctx, probe_arm_key) == 0) {
        ctx->plugin_storage[probe_arm_key] = 1;
        const std::vector<int> tick_payload{owner, 1 - owner, chance, anomaly};
        for (const State st :
             {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
            register_next_rounds_effect(ctx, st, owner, k1050TickNodeId,  99,
                                        tick_payload, &j151_1050_probe);
        }
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(949, effect_949_lowdmg_fullheal)
SKILL_EFFECT(1041, effect_1041_lowdmg_seal)
SKILL_EFFECT(1050, effect_1050_nodefeat_counted_anomaly)
