 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"

#include <abnormal-system/abnormal-types.h>

#include <functional>
#include <vector>

namespace {

 
EffectResult j5_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner >= 0 && owner <= 1) {
        ctx->ws.must_crit[owner] = true;
    }
    return EffectResult::kOk;
}

 
 
 
void j5_arm(BattleContext* ctx, int owner, int effect, int rounds,
            std::function<void(BattleContext*)> act) {
    if (!ctx || owner < 0 || owner > 1 || rounds <= 0 || !act) {
        return;
    }
    limited_skill::during(ctx, owner, effect, EventType::EVENT_SKILL_USED, rounds,
        [owner, act = std::move(act)](BattleContext* c, const BattleEvent& ev) {
             
            if (ev.actor == 1 - owner && !ev.used_attribute) act(c);
        });
}

 
std::vector<int> j5_pool6() {
    return {static_cast<int>(AbnormalStatusId::Burn),
            static_cast<int>(AbnormalStatusId::Frostbite),
            static_cast<int>(AbnormalStatusId::Poison),
            static_cast<int>(AbnormalStatusId::Paralysis),
            static_cast<int>(AbnormalStatusId::Fear),
            static_cast<int>(AbnormalStatusId::Sleep)};
}

}   

 

 
EffectResult effect_764_maxhp_cut_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 764, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 764, args,
                     "764 布局=[owner,target,回合,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 764, args,
                     "需要 owner/target ∈ {0,1}");
    j5_arm(ctx, owner, 764, args.int_args[2], [owner, opp, denom](BattleContext* c) {
        if (!g_core->reduce_max_hp_flat || denom <= 0 || c->getPet(opp).hp <= 0) {
            return;
        }
        const int cut = (max_hp_of(c, opp) + denom - 1) / denom;    
        if (cut > 0) {
            (void)g_core->reduce_max_hp_flat(c, opp, c->on_stage[opp], cut,  1);
        }
    });
    return EffectResult::kOk;
}

 
EffectResult effect_1151_all_boost_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1151, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1151, args,
                     "1151 布局=[owner,target,回合,级数]");
    const int owner = args.int_args[0];
    const int levels = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1151, args, "需要 owner ∈ {0,1}");
    j5_arm(ctx, owner, 1151, args.int_args[2], [owner, levels](BattleContext* c) {
        if (levels > 0) {
            all_stats_up(c, owner, levels);
        }
    });
    return EffectResult::kOk;
}

 
EffectResult effect_614_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 614, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 614, args,
                     "614 布局=[owner,target,回合,异常]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 614, args,
                     "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 614, args, "{1} 须为合法异常码");
    j5_arm(ctx, owner, 614, args.int_args[2], [owner, opp, anomaly](BattleContext* c) {
        if (g_core->apply_anomaly) {
            (void)g_core->apply_anomaly(c, opp, anomaly, random_anomaly_duration(), owner);
        }
    });
    return EffectResult::kOk;
}

 
EffectResult effect_559_pool6_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 559, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 559, args,
                     "559 布局=[owner,target,回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 559, args,
                     "需要 owner/target ∈ {0,1}");
    limited_skill::during(ctx,owner,559,EventType::EVENT_SKILL_USED,args.int_args[2],
        [owner,opp](BattleContext* c,const BattleEvent& ev) {
        if (ev.actor!=opp || ev.used_attribute) return;
        if (g_core->attach_random_anomalies) {
            (void)g_core->attach_random_anomalies(c, opp, j5_pool6(),  1,
                                                   100, owner,
                                                  ChanceSource::Skill);
        }
    });
    return EffectResult::kOk;
}

 
EffectResult effect_772_pool6_chance_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 772, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 772, args,
                     "772 布局=[owner,target,回合,概率]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 772, args,
                     "需要 owner/target ∈ {0,1}");
    j5_arm(ctx, owner, 772, args.int_args[2], [owner, opp, chance](BattleContext* c) {
        if (g_core->attach_random_anomalies) {
            (void)g_core->attach_random_anomalies(c, opp, j5_pool6(),  1, chance,
                                                  owner, ChanceSource::Skill);
        }
    });
    return EffectResult::kOk;
}

 
EffectResult effect_1228_random_or_break_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1228, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1228, args,
                     "1228 布局=[owner,target,回合,种数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1228, args,
                     "需要 owner/target ∈ {0,1}");
     
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 1228, args.int_args[2],
        {owner, opp, count, ctx->round_effect_start_round(owner, args.int_args[2])},
        [](BattleContext* c, const EffectArgs& a) {
            if (c->roundCount < a.int_args[3]) return EffectResult::kOk;
            const int s = a.int_args[0], t = a.int_args[1];
            if (executed_skill_this_round(c, t) && executed_skill_is_attack(c, t)) {
                const auto r = g_core->attach_random_anomalies(
                    c, t, anomaly_pool_all(), a.int_args[2], 100, s, ChanceSource::Skill);
                if (r.landed == r.requested) return EffectResult::kOk;
            }
            g_core->break_round_effects(c, t);
            return EffectResult::kOk;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1269_prehit_drain_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1269, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1269, args,
                     "1269 布局=[owner,target,回合,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1269, args,
                     "需要 owner/target ∈ {0,1}");
     
     
    limited_skill::during(ctx, owner, 1269, {EventType::EVENT_HIT, EventType::EVENT_SKILL_INVALID},
        args.int_args[2],
        [owner, opp, denom](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != opp || ev.target != owner || !executed_skill_is_attack(c, opp)) return;
            if (ev.type == EventType::EVENT_SKILL_INVALID && !ev.blocked) return;
            if (g_core && g_core->drain_hp && denom > 0)
                (void)g_core->drain_hp(c, owner, opp, denom);
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1585_must_crit_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1585, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1585, args,
                     "1585 布局=[owner,target,回合,必暴回合]");
    const int owner = args.int_args[0];
    const int next = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 1585, args, "需要 owner ∈ {0,1}");
    j5_arm(ctx, owner, 1585, args.int_args[2], [owner, next](BattleContext* c) {
        if (next > 0) {
             
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, owner, 1585, next,
                                        {owner}, &j5_must_crit_tick);
        }
    });
    return EffectResult::kOk;
}

 
EffectResult effect_1833_attack_nullify_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1833, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1833, args,
                     "1833 布局=[owner,target,回合,压制回合]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int next = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1833, args,
                     "需要 owner/target ∈ {0,1}");
    j5_arm(ctx, owner, 1833, args.int_args[2], [owner, opp, next](BattleContext* c) {
        if (next <= 0) {
            return;
        }
         
         
        (void)c->rule_center_.grant_attack_nullify(
             owner,  1833,  opp,
             next,  c->roundCount + 1, EffectScope::ON_STAGE,
            c->round_effect_valid_id[owner]);
    });
    return EffectResult::kOk;
}

 
EffectResult effect_1884_pp_down_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1884, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1884, args,
                     "1884 布局=[owner,target,回合,点数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1884, args,
                     "需要 owner/target ∈ {0,1}");
    auto reduce = [opp, points](BattleContext* c) {
        if (g_core->pp_reduce && points > 0) g_core->pp_reduce(c, opp, points);
    };
    j5_arm(ctx, owner, 1884, args.int_args[2], reduce);
    return EffectResult::kOk;
}

SKILL_EFFECT(764, effect_764_maxhp_cut_window);
SKILL_EFFECT(1151, effect_1151_all_boost_window);
SKILL_EFFECT(614, effect_614_anomaly_window);
SKILL_EFFECT(559, effect_559_pool6_window);
SKILL_EFFECT(772, effect_772_pool6_chance_window);
SKILL_EFFECT(1228, effect_1228_random_or_break_window);
SKILL_EFFECT(1269, effect_1269_prehit_drain_window);
SKILL_EFFECT(1585, effect_1585_must_crit_window);
SKILL_EFFECT(1833, effect_1833_attack_nullify_window);
SKILL_EFFECT(1884, effect_1884_pp_down_window);
