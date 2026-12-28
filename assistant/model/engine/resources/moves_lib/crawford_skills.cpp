#include <utils/sbs_rand.h>
#include "foe_bound.h"
#include "ade_d43d5761_carrier.h"
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"
#include "feedback_reset.h"
#include "ramp_uses.h"
#include "use_window.h"
#include "../absorb.h"
#include "limited_skill.h"
#include "../crawford_runtime.h"

namespace {

 
constexpr int kMark = 2231;
constexpr int kFifthSkillId = 37358;    
constexpr int kParalysis = static_cast<int>(AbnormalStatusId::Paralysis);   

 
 
void light_construct(BattleContext* ctx, int owner, int bit) {
    ElfPet& host = ctx->getPet(owner);
    const int cur = crawford_constructs(host);
    if (cur & bit) {
        return;
    }
    crawford_set_constructs(host, cur | bit);
}

 
 
void payload_break_rounds(BattleContext* ctx, int owner) {
    if (g_core && g_core->break_round_effects) {
        g_core->break_round_effects(ctx, 1 - owner);
    }
}

 
 
 
void payload_opp_next_attack_reduce(BattleContext* ctx, int owner) {
    auto& store = ctx->plugin_storage;
    crawford_pub_opp_reduce(store, owner, true);
    store[kCrawfordPubOppReduceBase + 100 + owner] = ctx->watcher_valid_id[1 - owner];
    if (store.count(kCrawfordPubOppReduceBase + 200 + owner)) {
        return;
    }
    store[kCrawfordPubOppReduceBase + 200 + owner] = 1;
    const auto pending = [owner](BattleContext* c, int bucket_owner) {
        return bucket_owner == owner && c->resolvedDamage.defenderId == owner
            && crawford_pub_opp_reduce(c->plugin_storage, owner)
            && std::any_cast<int>(c->plugin_storage[kCrawfordPubOppReduceBase + 100 + owner])
                   == c->watcher_valid_id[1 - owner];
    };
    ctx->register_damage_effect(DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [owner, pending](BattleContext* c, int bucket_owner) {
            if (pending(c, bucket_owner)) {
                c->ws.damage_reduce_add[owner][0] += 50;
            }
        }, EffectScope::TEAM, BattleCallbackCopy::Audited);
     
    ctx->register_damage_effect(DamagePhase::REDUCE_END, owner, DamageEffectCategory::MITIGATE,
        [owner, pending](BattleContext* c, int bucket_owner) {
            if (pending(c, bucket_owner)) {
                c->ws.damage_reduce_add[owner][0] -= 50;
                crawford_pub_opp_reduce(c->plugin_storage, owner, false);
            }
        }, EffectScope::TEAM, BattleCallbackCopy::Audited);
}

 
void payload_pp_free(BattleContext* ctx, int owner) {
    ctx->ws.skill_pp_cost_consumed[owner] = true;
}

 
void payload_damage_amp(BattleContext* ctx, int owner) {
    ctx->ws.damage_add_pct[owner] += 50.0f;
}

 

 
 
 
EffectResult effect_46_block_attacks(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::DAMAGE), ~0ULL,  0,
         0, ctx->roundCount,  0,  false,
        EffectScope::ON_STAGE,  -1,  counts,
         46);
    return EffectResult::kOk;
}

 
EffectResult effect_1672_drain_flat(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    if (owner < 0 || owner > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp >= max_hp_of(ctx, owner)) {
        return EffectResult::kOk;    
    }
    (void)g_core->drain_hp_amount(ctx, owner, 1-owner, amount);
    return EffectResult::kOk;
}

 
EffectResult effect_954_low_hp_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(owner).hp < ctx->getPet(target).hp) {
        ctx->ws.preemptive_level[owner] += 1;
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1398_clear_boost_or_status(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int c1 = args.int_args[2];
    const int s1 = args.int_args[3];
    const int c2 = args.int_args[4];
    const int s2 = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || !g_core) {
        return EffectResult::kOk;
    }
    if (!g_core->clear_stat_boosts || !g_core->apply_anomaly_checked)
        return EffectResult::kOk;
     
    if (g_core->clear_stat_boosts(ctx, target) <= 0) return EffectResult::kOk;
    const auto result = g_core->apply_anomaly_checked(
        ctx, target, s1, random_anomaly_duration(), owner, c1, ChanceSource::Skill);
    if (anomaly_triggered(result)) return EffectResult::kOk;
    (void)g_core->apply_anomaly_checked(
        ctx, target, s2, random_anomaly_duration(), owner, c2, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
EffectResult effect_1876_reflect_drops(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int times = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || times <= 0 || !g_core) {
        return EffectResult::kOk;
    }
     
    int neg_slots[6];
    int neg_count = 0;
    for (int i = 0; i < 6; ++i) {
        if (ctx->ability_levels[owner][i] < 0) {
            neg_slots[neg_count++] = i;
        }
    }
    if (neg_count == 0) {
        return EffectResult::kOk;    
    }
    if (!g_core->stat_drop || !g_core->clear_stat_drops) {
        return EffectResult::kOk;
    }
    bool mirrored = false;
    for (int i = 0; i < neg_count; ++i) {
        const StatDropResult r = g_core->stat_drop(ctx, target, neg_slots[i],
                                                   -ctx->ability_levels[owner][neg_slots[i]],
                                                    owner);
         
         
        if (r == StatDropResult::SUCCESS) {
            mirrored = true;
        }
    }
    finish_drop_feedback(ctx, owner, mirrored);
    if (mirrored) {
         
         
        foe_bound::counted(ctx, owner, 1876, SealKind::SEAL_ALL, times, false);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1400_break_retaliate(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 5) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int status = args.int_args[4];
    if (owner < 0 || owner > 1 || rounds <= 0 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    limited_skill::during(ctx, owner, 1400, EventType::EVENT_BREAK, rounds,
        [owner, chance, status](BattleContext* c, const BattleEvent& ev) {
            if (ev.target == owner) {
                (void)g_core->apply_anomaly_checked(c, 1 - owner, status,
                                                    random_anomaly_duration(), owner, chance,
                                                    ChanceSource::Skill);
            }
        },  false);
    return EffectResult::kOk;
}

 
EffectResult effect_1475_pink_reduce(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int pct = args.int_args[3];
    if (owner < 0 || owner > 1 || rounds <= 0 || pct <= 0) {
        return EffectResult::kOk;
    }
     
    const int start = ctx->round_effect_start_round(owner, rounds);
    auto& stamp = ctx->getPet(owner).on_stage_storage[1475];
    const int generation = any_int_or(stamp) + 1;
    stamp = generation;
    const int epoch = ctx->round_effect_valid_id[owner];
    ctx->register_pink_damage_effect(
        PinkDamagePhase::REDUCE_EXTRA, owner,
        [owner, start, rounds, pct, epoch, generation](BattleContext* c, int side) {
            if (!c || side != owner || c->resolvedPink.target != owner
                || c->resolvedPink.final <= 0 || c->roundCount < start
                || c->roundCount >= start + rounds || c->round_effect_valid_id[owner] != epoch)
                return;
            const auto& state = c->getPet(owner).on_stage_storage;
            auto it = state.find(1475);
            if (it != state.end() && any_int_or(it->second) == generation)
                c->resolvedPink.final = c->resolvedPink.final * (100 - pct) / 100;
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

 
EffectResult effect_1397_all_stats(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int delta = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || delta <= 0 || denom <= 0) {
        return EffectResult::kOk;
    }
    int boost = delta;
    if (ctx->getPet(owner).hp * denom < max_hp_of(ctx, owner)) {
        boost = delta * 2;    
    }
    all_stats_up(ctx, owner, boost);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_1892_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 5 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    const int denom = args.int_args[3];
    const int true_dmg = args.int_args[4];
     
     
    if (!executed_skill_this_round(ctx, owner)) return EffectResult::kOk;
    const bool after = ctx->currentState == State::BATTLE_FIRST_AFTER_ACTION
                    || ctx->currentState == State::BATTLE_SECOND_AFTER_ACTION;
    if (after && ctx->ws.skill_resolution_flags[owner].allowAttackDamagePipeline)
        return EffectResult::kOk;
    int drain = amount;
    if (ctx->getPet(owner).hp * denom < max_hp_of(ctx, owner)) {
        drain *= 2;    
    }
     
    const auto taken = absorb_hp::take(ctx, owner, target, drain, DamageKind::FIXED);
    if (taken.immune && true_dmg > 0 && ctx->getPet(target).hp > 0 && g_core->deal_true_damage) {
        g_core->deal_true_damage(ctx, target, true_dmg, owner);
    }
    return EffectResult::kOk;
}

EffectResult effect_1892_window(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    const std::vector<int> tick_args{owner, args.int_args[1], args.int_args[3],
                                     args.int_args[4], args.int_args[5]};
    for (State st : {State::BATTLE_FIRST_ATTACK_DAMAGE, State::BATTLE_SECOND_ATTACK_DAMAGE,
                     State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION})
        register_window_from_now(ctx, st, owner, 1892, rounds, tick_args, &effect_1892_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1926_penetrate(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_penetrate(
        owner, RuleCategory::PENETRATE_ATTACK,  owner,  1,
         true,  false,
         counts,  0, ctx->roundCount,
        EffectScope::ON_STAGE,  1926);
    return EffectResult::kOk;
}

 
EffectResult effect_937_prio_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int target = args.int_args[1];
    const int drop = args.int_args[2];
    if (target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[target] -= drop;
    return EffectResult::kOk;
}

EffectResult effect_937_hit_status(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int rounds = args.int_args[4];
    const int prio_drop = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, status, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    if (anomaly_triggered(r)) {
        return EffectResult::kOk;
    }
    if (rounds > 0 && prio_drop != 0) {
         
        const std::vector<int> tick_args{owner, target, prio_drop};
        foe_bound::round(ctx, owner, State::BATTLE_FIRST_MOVE_RIGHT, 937, rounds,
                         ctx->roundCount + 1, tick_args, &effect_937_prio_tick);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1747_break_then_immune(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 3 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int counts = args.int_args[2];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || counts <= 0) {
        return EffectResult::kOk;
    }
    if (!g_core->break_round_effects || g_core->break_round_effects(ctx, target) != BreakResult::SUCCESS) {
        return EffectResult::kOk;
    }
    ctx->rule_center_.grant_immune(
        owner, static_cast<int>(ImmunityType::ANOMALY), ~0ULL,  0,
         0, ctx->roundCount,  0,  false,
        EffectScope::ON_STAGE,  -1,  counts,
         1747);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1600_switch_round_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || target == owner
        || ctx->getPet(target).hp <= 0) {
        return EffectResult::kOk;
    }
    (void)g_core->apply_anomaly_checked(ctx, target, status, random_anomaly_duration(),
                                        owner, chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

EffectResult effect_1600_paralysis_chain(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int chance = args.int_args[2];
    const int status = args.int_args[3];
    const int crit_rounds = args.int_args[4];
    const int switch_rounds = args.int_args[5];
    const int sw_chance = args.int_args[6];
    const int sw_status = args.int_args[7];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
        ctx, target, status, random_anomaly_duration(), owner, chance, ChanceSource::Skill);
    const bool landed = anomaly_triggered(r);
    if (!landed) {
         
        if (crit_rounds > 0) {
            const std::vector<int> tick_args{owner, target};
            register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 1600, crit_rounds,
                                        tick_args,
                                        [](BattleContext* c, const EffectArgs& a) -> EffectResult {
                                            if (!c || !a.int_args || a.int_count < 1) {
                                                return EffectResult::kOk;
                                            }
                                            c->ws.must_crit[a.int_args[0]] = true;
                                            return EffectResult::kOk;
                                        });
        }
        return EffectResult::kOk;
    }
    if (switch_rounds > 0) {
         
        limited_skill::during(ctx, owner, 1600, EventType::EVENT_SWAP, switch_rounds,
            [owner, target, sw_chance, sw_status](BattleContext* c, const BattleEvent& ev) {
                if (ev.actor != target) return;
                register_round_effect(c, State::BATTLE_ROUND_START, owner, 1600, 1,
                                      {owner, target, sw_chance, sw_status},
                                      &effect_1600_switch_round_tick);
            });
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1323_damage_heal(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 3 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    const int dmg = ctx->resolvedDamage.final;
    if (dmg <= 0) {
        return EffectResult::kOk;
    }
    const int before = ctx->getPet(owner).hp;
    g_core->heal_amount(ctx, owner, dmg * pct / 100);
    const int healed = ctx->getPet(owner).hp - before;
    if (ctx->resolvedDamage.isCrit && healed > 0 && g_core->deal_pink_damage) {
        g_core->deal_pink_damage(ctx, target, healed, DamageKind::PERCENT_VALUE, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1156_full_restore(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !g_core || !g_core->heal_amount) {
        return EffectResult::kOk;
    }
     
    const bool down = ctx->getPet(1 - owner).hp <= 0;
    limited_skill::watch(ctx, owner, 1156, EventType::EVENT_DEATH, WatcherScope::ON_STAGE, 1,
        [owner, down](BattleContext* c, const BattleEvent& ev) {
            if (ev.target != 1 - owner || (ev.actor != owner && !down)) return false;
            ElfPet& self = c->getPet(owner);
            const int max_hp = std::max(1, self.numericalBase[NumericalPropertyIndex::HP]);
            if (self.hp < max_hp) {
                g_core->heal_amount(c, owner, max_hp - self.hp);
            }
            for (Skills& s : self.skills) {
                if (s.pp >= 0) {
                    s.pp = s.maxPP;
                }
            }
            return true;
        });
    return EffectResult::kOk;
}

 
EffectResult effect_1563_lose_hp_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 5 || !g_core || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int loss = args.int_args[2];
    const int fixed = args.int_args[3];
    const int thresh = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    ElfPet& self = ctx->getPet(owner);
    if (self.hp < thresh) {
        const int dmg = fixed * 2;
        self.hp = 0;    
        g_core->fixed_damage(ctx, target, dmg);
    } else {
        self.hp -= loss;
        g_core->fixed_damage(ctx, target, fixed);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1122_all_drop_or_status(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 4 || !g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int amount = args.int_args[2];
    const int status = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || amount <= 0) {
        return EffectResult::kOk;
    }
    int blocked = 0;
    for (int i = 0; i < 6; ++i) {
        if (g_core->stat_drop(ctx, target, i, amount,  owner) != StatDropResult::SUCCESS) {
            ++blocked;
        }
    }
    if (blocked == 6 && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, target, status,  -1, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1444_power_by_hp(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != 1  ) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= static_cast<int>(ctx->getPet(owner).skills.size())) {
        return EffectResult::kOk;
    }
    const int base = ctx->getPet(owner).skills[static_cast<std::size_t>(idx)].power;
    const int max_hp = max_hp_of(ctx, owner);
    const int lost = max_hp - ctx->getPet(owner).hp;
    if (base <= 0 || lost <= 0) {
        return EffectResult::kOk;
    }
    ctx->ws.skill_power_view[owner] += base * lost / max_hp;
    return EffectResult::kOk;
}

 
EffectResult effect_1419_clear_both(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 4 || !g_core) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int immune_counts = args.int_args[2];
    const int pp_count = args.int_args[3];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int a = g_core->clear_stat_boosts ? g_core->clear_stat_boosts_as(ctx, owner, owner) : 0;
    const int b = g_core->clear_stat_boosts ? g_core->clear_stat_boosts(ctx, target) : 0;
    if (a <= 0 && b <= 0) {
        return EffectResult::kOk;    
    }
    if (immune_counts > 0) {
        ctx->rule_center_.grant_immune(
            owner, static_cast<int>(ImmunityType::ANOMALY), ~0ULL,  0,
             0, ctx->roundCount,  0,  false,
            EffectScope::ON_STAGE,  -1,  immune_counts,
             1419);
    }
    if (pp_count > 0 && g_core->pp_reduce) {
         
        ElfPet& opp = ctx->getPet(target);
        std::vector<int> candidates;
        for (std::size_t i = 0; i < opp.skills.size(); ++i) {
            if (opp.skills[i].pp > 0) {
                candidates.push_back(static_cast<int>(i));
            }
        }
        for (int n = 0; n < pp_count && !candidates.empty(); ++n) {
            const int pick = choose_skill_range(*ctx, 1419, 0, owner, target, 0, static_cast<int>(candidates.size()) - 1);
            (void)g_core->pp_zero_slot(ctx, target, candidates[pick], owner);
            candidates.erase(candidates.begin() + static_cast<std::ptrdiff_t>(pick));
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1574_scaling_pink(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 5 || !g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int step = args.int_args[3];
    const int cap = args.int_args[4];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int uses = any_int_or(ramp_count(ctx, owner, 1574));
    const int pct = std::min(cap, args.int_args[2] + std::max(0, uses - 1) * step);
    const int atk = ctx->ws.battle_attrs[owner][NumericalPropertyIndex::PHYSICAL_ATTACK];
    const int spd = ctx->ws.battle_attrs[owner][NumericalPropertyIndex::SPEED];
    const int amount = (atk + spd) * pct / 100;
    if (amount > 0) {
        g_core->deal_pink_damage(ctx, target, amount, DamageKind::PERCENT_VALUE, owner);
    }
    const int next = std::min(cap, pct + step);
     
    crawford_moves_rt(ctx->plugin_storage, owner).tune_1574_pct = next;
    return EffectResult::kOk;
}

 

 
EffectResult effect_2149_construct1(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        light_construct(ctx, owner, 1);
        payload_break_rounds(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2150_construct2(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        light_construct(ctx, owner, 2);
        payload_opp_next_attack_reduce(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2151_construct3(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        light_construct(ctx, owner, 4);
        payload_pp_free(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2152_construct4(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->is_second_mover(owner)) {
        light_construct(ctx, owner, 8);
        payload_damage_amp(ctx, owner);
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_2153_copy_constructs(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int lit = crawford_constructs(ctx->getPet(owner));
    if (lit & 1) {
        payload_break_rounds(ctx, owner);
    }
    if (lit & 2) {
        payload_opp_next_attack_reduce(ctx, owner);
    }
    if (lit & 4) {
        payload_pp_free(ctx, owner);
    }
    if (lit & 8) {
        payload_damage_amp(ctx, owner);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_2154_deleermo_action(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->declare_extra_action(owner);
    return EffectResult::kOk;
}

 
 
EffectResult effect_2155_fifth_conditional(BattleContext* ctx, const EffectArgs& args) {
    if (!args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    const int count = crawford_count_constructs(crawford_constructs(ctx->getPet(owner)));
    if (count < 2 && g_core && g_core->drain_hp) {
        g_core->drain_hp(ctx, owner, target,  3);
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(46, effect_46_block_attacks);
SKILL_EFFECT(1672, effect_1672_drain_flat);
SKILL_EFFECT(954, effect_954_low_hp_priority);
SKILL_EFFECT(1398, effect_1398_clear_boost_or_status);
SKILL_EFFECT(1876, effect_1876_reflect_drops);
SKILL_EFFECT(1400, effect_1400_break_retaliate);
SKILL_EFFECT(1475, effect_1475_pink_reduce);
SKILL_EFFECT(1397, effect_1397_all_stats);
SKILL_EFFECT(1892, effect_1892_window);
SKILL_EFFECT(1926, effect_1926_penetrate);
SKILL_EFFECT(937, effect_937_hit_status);
SKILL_EFFECT(1747, effect_1747_break_then_immune);
SKILL_EFFECT(1600, effect_1600_paralysis_chain);
SKILL_EFFECT(1323, effect_1323_damage_heal);
SKILL_EFFECT(1156, effect_1156_full_restore);
SKILL_EFFECT(1563, effect_1563_lose_hp_fixed);
SKILL_EFFECT(1122, effect_1122_all_drop_or_status);
SKILL_EFFECT(1444, effect_1444_power_by_hp);
SKILL_EFFECT(1419, effect_1419_clear_both);
CARRY_EFFECT(1574, watch_ramp_uses)
SKILL_EFFECT(1574, effect_1574_scaling_pink);
SKILL_EFFECT(2149, effect_2149_construct1);
SKILL_EFFECT(2150, effect_2150_construct2);
SKILL_EFFECT(2151, effect_2151_construct3);
SKILL_EFFECT(2152, effect_2152_construct4);
SKILL_EFFECT(2153, effect_2153_copy_constructs);
SKILL_EFFECT(2154, effect_2154_deleermo_action);
SKILL_EFFECT(2155, effect_2155_fifth_conditional);
