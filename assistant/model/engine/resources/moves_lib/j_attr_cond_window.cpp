#include <utils/sbs_rand.h>
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "ade_c96f4dff_window.h"
#include "limited_skill.h"

#include <memory>

namespace {

constexpr int kActionSelectSkill = 1;    

 
constexpr ChanceOption kPool6[] = {{2, 1}, {5, 1}, {1, 1}, {0, 1}, {6, 1}, {8, 1}};

 
 
template <typename Fn>
inline void watch_attr_use(BattleContext* ctx, int self, int rounds, std::vector<int> payload,
                           Fn fn, int effect = 0) {
    auto on_use = [self, payload, fn](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core) {
                return;
            }
            if (ev.target != self || !ev.used_attribute) {
                return;    
            }
            const int user = ev.actor;
            if (user < 0 || user > 1) {
                return;
            }
            std::vector<int> ints{self, user};
            ints.insert(ints.end(), payload.begin(), payload.end());
            EffectArgs args;
            args.int_args = ints.data();
            args.int_count = static_cast<int>(ints.size());
            fn(c, args);
        };
    if (effect) {
        limited_skill::during(ctx, self, effect, EventType::EVENT_SKILL_USED, rounds, on_use);
    } else {
        ctx->event_center_.register_watcher(EventType::EVENT_SKILL_USED, self, ctx->roundCount,
            rounds, false, on_use, WatcherScope::TEAM);
    }
}

 
EffectResult effect_163_attr_random_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 163, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 163, args,
                     "163 布局=[owner,target,回合]（int_count>=3）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 163, args,
                     "需要侧位合法且回合>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    watch_attr_use(ctx, self, rounds, {}, [](BattleContext* c, const EffectArgs& a) {
        const int self2 = a.int_args[0];
        const int user = a.int_args[1];
        const int pick = choose_skill_slot(*c, 163, 0, self2, user, kPool6);
        (void)g_core->apply_anomaly_checked(c, user, pick, random_anomaly_duration(), self2,
                                            100, ChanceSource::Skill);
    });
    return EffectResult::kOk;
}

 
EffectResult effect_1100_amp_tick(BattleContext* ctx, const EffectArgs& args);

 
EffectResult effect_1100_attr_random_or_amp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1100, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1100, args,
                     "1100 布局=[owner,target,回合,增幅回合,增幅%]（int_count>=5）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int boost_rounds = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && boost_rounds > 0 && pct > 0,
                     1100, args, "需要侧位合法且回合/增幅>0");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    limited_skill::otherwise(ctx, self, 1100, rounds, {boost_rounds, pct},
        [](BattleContext* c, int owner, int foe, const int* p) {
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, owner, 1100, p[0],
                                        {owner, 0, p[1]}, &effect_1100_amp_tick);
        });
    watch_attr_use(ctx, self, rounds, {boost_rounds, pct},
                   [](BattleContext* c, const EffectArgs& a) {
        const int self2 = a.int_args[0];
        const int user = a.int_args[1];
        limited_skill::responded(c, self2, 1100);
        const int br = a.int_args[2];
        const int p = a.int_args[3];
        const int pick = choose_skill_slot(*c, 1100, 0, self2, user, kPool6);
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, user, pick, random_anomaly_duration(), self2, 100, ChanceSource::Skill);
        if (anomaly_triggered(r)) {
            return;    
        }
         
        const std::vector<int> tick{self2, 0, p};
        register_next_rounds_effect(c, State::BATTLE_ROUND_START, self2, 1100, br, tick,
                                    &effect_1100_amp_tick);
    }, 1100);
    return EffectResult::kOk;
}

 
EffectResult effect_1100_amp_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int pct = args.int_args[2];
    if (self < 0 || self > 1 || pct == 0) {
        return EffectResult::kOk;
    }
    ctx->ws.damage_add_pct[self] += static_cast<float>(pct);
    return EffectResult::kOk;
}

 
EffectResult effect_1102_attr_anomaly_or_shrink(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1102, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1102, args,
                     "1102 布局=[owner,target,回合,异常码,分母]（int_count>=5）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && denom > 0, 1102, args,
                     "需要侧位合法且回合/分母>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1102, args, "异常码非法");
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->reduce_max_hp_flat) {
        return EffectResult::kOk;
    }
    limited_skill::otherwise(ctx, self, 1102, rounds, {denom},
        [](BattleContext* c, int owner, int foe, const int* p) {
            g_core->reduce_max_hp_flat(c, foe, c->on_stage[foe], max_hp_of(c, foe) / p[0], 1);
        });
    watch_attr_use(ctx, self, rounds, {anomaly, denom},
                   [](BattleContext* c, const EffectArgs& a) {
        const int self2 = a.int_args[0];
        const int user = a.int_args[1];
        limited_skill::responded(c, self2, 1102);
        const int anomaly2 = a.int_args[2];
        const int denom2 = a.int_args[3];
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, user, anomaly2, random_anomaly_duration(), self2, 100, ChanceSource::Skill);
        if (anomaly_triggered(r)) {
            return;
        }
         
        const int slot = c->on_stage[user];
        (void)g_core->reduce_max_hp_flat(c, user, slot, max_hp_of(c, user) / denom2,  1);
    }, 1102);
    return EffectResult::kOk;
}

 
EffectResult effect_1348_attr_random_or_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1348, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1348, args,
                     "1348 布局=[owner,target,回合,种数]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int kinds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && kinds > 0, 1348, args,
                     "需要侧位合法且回合/种数>0");
    if (!g_core || !g_core->attach_random_anomalies || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    limited_skill::otherwise(ctx, self, 1348, rounds, {},
        [](BattleContext* c, int owner, int foe, const int* p) {
            g_core->break_round_effects(c, foe);
        });
    watch_attr_use(ctx, self, rounds, {kinds}, [](BattleContext* c, const EffectArgs& a) {
        const int self2 = a.int_args[0];
        const int user = a.int_args[1];
        limited_skill::responded(c, self2, 1348);
        const int k = a.int_args[2];
        const RandomAnomalyResult r = g_core->attach_random_anomalies(
            c, user, anomaly_pool_all(), k,  100, self2,
            ChanceSource::Skill);

        if (r.landed > 0) {
            return;    
        }
        (void)g_core->break_round_effects(c, user);    
    }, 1348);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1391_attr_anomaly_or_break(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1391, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1391, args,
                     "1391 布局=[owner,target,回合,异常码]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int anomaly = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0, 1391, args,
                     "需要侧位合法且回合>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1391, args, "异常码非法");
    if (!g_core || !g_core->apply_anomaly_checked || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    limited_skill::otherwise(ctx, self, 1391, rounds, {},
        [](BattleContext* c, int owner, int foe, const int* p) {
            g_core->break_round_effects(c, foe);
        });
    watch_attr_use(ctx, self, rounds, {anomaly}, [](BattleContext* c, const EffectArgs& a) {
        const int self2 = a.int_args[0];
        const int user = a.int_args[1];
        limited_skill::responded(c, self2, 1391);
        const int anomaly2 = a.int_args[2];
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            c, user, anomaly2, random_anomaly_duration(), self2, 100, ChanceSource::Skill);
        if (!anomaly_triggered(r)) {
            (void)g_core->break_round_effects(c, user);
        }
    }, 1391);
    return EffectResult::kOk;
}

 
EffectResult effect_1637_attr_hit_invalid(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1637, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1637, args,
                     "1637 布局=[owner,target,回合,失效回合]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int null_rounds = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && null_rounds > 0, 1637, args,
                     "需要侧位合法且回合>0");
    if (!g_core) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, self, 1637, EventType::EVENT_SKILL_USED, rounds,
        [self, null_rounds](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != self || ev.actor != 1 - self || !ev.used_attribute) return;
            c->grant_skill_invalid(self, ev.actor, -1, 1637, SealKind::SEAL_ATTRIBUTE_HIT,
                0, null_rounds, false, EffectScope::ON_STAGE, EffectWindowKind::NextRounds);
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1717_attr_flat_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1717, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1717, args,
                     "1717 布局=[owner,target,回合,减伤回合,减伤点]（int_count>=5）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int rd = args.int_args[3];
    const int flat = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && rd > 0 && flat > 0, 1717, args,
                     "需要侧位合法且回合/点数>0");
    if (!g_core) {
        return EffectResult::kOk;
    }
     
     
    limited_skill::monitor_foe(ctx, self, 1717, rounds,
        [self, rd, flat](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != 1 - self || !ev.used_attribute) return;
            limited_skill::cancel(c, ev.actor, 1717, EventType::EVENT_SKILL_USED);
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, ev.actor, 1717, rd,
                {ev.actor, flat}, [](BattleContext* b, const EffectArgs& a) {
                    const int side = a.int_args[0];
                    const int amount = a.int_args[1];
                    const int epoch = b->round_effect_valid_id[side];
                     
                    b->register_damage_effect(DamagePhase::LEGACY_REDUCE, side, DamageEffectCategory::AMP,
                        [round=b->roundCount, epoch, amount](BattleContext* battle, int owner) {
                            auto& d = battle->resolvedDamage;
                            if (battle->roundCount == round && battle->round_effect_valid_id[owner] == epoch
                                && d.attackerId == owner && d.isRed)
                                d.final = std::max(0, d.final - amount);
                        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
                    return EffectResult::kOk;
                });
        });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1266_attr_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1266, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1266, args,
                     "1266 布局=[owner,target,回合,次数]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int counts = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && counts > 0, 1266, args,
                     "需要侧位合法且回合/次数>0");
    if (!g_core || !g_core->seal_skill) {
        return EffectResult::kOk;
    }
    watch_attr_use(ctx, self, rounds, {counts}, [](BattleContext* c, const EffectArgs& a) {
        const int self2 = a.int_args[0];
        const int user = a.int_args[1];
        const int n = a.int_args[2];
        (void)g_core->seal_skill(c,  self2,  user,  1266,
                                  false,  true,  n,
                                  0,  true,
                                  -1, EffectScope::ON_STAGE,
                                  false,  100,
                                  false);
    });
    return EffectResult::kOk;
}

 
 
EffectResult effect_1890_attr_pink_reduce(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1890, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1890, args,
                     "1890 布局=[owner,target,回合,次数,减伤%]（int_count>=5）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int counts = args.int_args[3];
    const int pct = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && rounds > 0 && counts > 0 && pct > 0 && pct <= 100,
                     1890, args, "需要侧位合法且回合/次数>0、0<减伤≤100");
    if (!g_core) {
        return EffectResult::kOk;
    }
    ade_c96f4dff_window::watch(ctx, self, 1890, rounds, true, [self, counts, pct](BattleContext* c) {
        auto& storage = c->getPet(self).on_stage_storage;
        constexpr int left = 4450187;
        storage[left] = counts;
        if (storage.count(4450188)) return;
        storage[4450188] = 1;
        c->register_pink_damage_effect(
            PinkDamagePhase::REDUCE_EXTRA, self,
            [pct](BattleContext* b, int side) {
                auto& value = b->getPet(side).on_stage_storage[4450187];
                int n = any_int_or(value);
                auto& pk = b->resolvedPink;
                if (n <= 0 || pk.target != side || pk.final <= 0) return;
                pk.final = pk.final * (100 - pct) / 100;
                value = n - 1;
            });
    });
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(163, effect_163_attr_random_anomaly)
SKILL_EFFECT(1100, effect_1100_attr_random_or_amp)
SKILL_EFFECT(1102, effect_1102_attr_anomaly_or_shrink)
SKILL_EFFECT(1348, effect_1348_attr_random_or_break)
SKILL_EFFECT(1391, effect_1391_attr_anomaly_or_break)
SKILL_EFFECT(1637, effect_1637_attr_hit_invalid)
SKILL_EFFECT(1717, effect_1717_attr_flat_reduce)
SKILL_EFFECT(1266, effect_1266_attr_seal_attack)
SKILL_EFFECT(1890, effect_1890_attr_pink_reduce)
