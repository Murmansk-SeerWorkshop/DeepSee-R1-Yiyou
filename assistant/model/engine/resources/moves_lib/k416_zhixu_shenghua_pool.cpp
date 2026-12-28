 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <abnormal-system/abnormal-types.h>

#include <functional>
#include <vector>

namespace {

 
constexpr int k519TickAudit     = 1005190001;
constexpr int k1720DmgAudit     = 1017200001;
constexpr int k1476DropAudit    = 1014760001;
constexpr int k1757RemainAudit  = 1017570001;
constexpr int k1757PayloadAudit = 1017570002;
constexpr int k1758SwordAudit   = 1017580001;
constexpr int k1758PpAudit      = 1017580002;
constexpr int k1759PpAudit      = 1017590001;
constexpr int k1760UpAudit      = 1017600001;
constexpr int k1762LandAudit    = 1017620001;
constexpr int k1762PrioAudit    = 1017620002;

 
constexpr int k1757RemainKey  = 17570;       
constexpr int k416WatchBase   = 99470000;    
constexpr int k416PendingBase = 99470010;    
constexpr int k416StampBase   = 99470020;    
constexpr int k416DmgBase     = 99470030;    
constexpr int k416SwordBase   = 4694000;     
constexpr int k416MarkBase    = 4694010;     

 
int mark_layers(const BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(k416MarkBase + side * 6 + slot);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

int sword_count(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return 0;
    }
    const auto it = ctx->plugin_storage.find(k416SwordBase + side);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second, 0);
}

int on_stage_slot(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return -1;
    }
    const int slot = ctx->on_stage[side];
    return (slot >= 0 && slot < 6) ? slot : -1;
}

 
 
EffectResult k416_519_tick(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 519, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 519, args,
                     "519 tick 布局=[owner,opp,每次回复量]");
    const int owner = args.int_args[0];
    const int heal = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && heal > 0, 519, args, "需要 owner∈{0,1} 且回复量>0");
    int states = 0;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] != 0) {
            ++states;
        }
    }
    if (states <= 0) {
        return EffectResult::kOk;    
    }
    const int amount = states * heal;
    if (g_core && g_core->heal_amount) {
        g_core->heal_amount(ctx, owner, amount);
    }
    ctx->plugin_storage[k519TickAudit] = amount;
    return EffectResult::kOk;
}

EffectResult effect_519_state_heal_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 519, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 519, args,
                     "519 布局=[owner,target,回合,每次回复量]");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int heal = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && rounds > 0 && heal > 0, 519, args,
                     "需要 owner∈{0,1} 且 回合/回复量>0");
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 519, rounds, {owner, 1 - owner, heal},
                              &k416_519_tick);
    }
    return EffectResult::kOk;
}

 
EffectResult effect_1720_shield_true_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1720, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1720, args,
                     "1720 布局=[owner,target,百分比]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1720, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(pct > 0, 1720, args, "需要 百分比>0");
    if (!g_core || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    const int shield = ctx->getPet(target).shield_bank_.total();
    if (shield <= 0) {
        return EffectResult::kOk;    
    }
    const int amount = shield * pct / 100;
    if (amount <= 0) {
        return EffectResult::kOk;
    }
    g_core->deal_true_damage(ctx, target, amount, owner);
    ctx->plugin_storage[k1720DmgAudit] = amount;
    return EffectResult::kOk;
}

 
EffectResult effect_1476_all_drop_lowhp_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1476, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1476, args,
                     "1476 布局=[owner,target,降幅,低体分母]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int drop = args.int_args[2];
    const int denom = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1476, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(drop > 0 && denom > 0, 1476, args, "需要 降幅/分母>0");
    if (!g_core || !g_core->stat_drop) {
        return EffectResult::kOk;
    }
     
    const bool low = ctx->getPet(owner).hp * denom < max_hp_of(ctx, owner);
    const int per = low ? drop * 2 : drop;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_drop(ctx, target, i, per, owner);
    }
    ctx->plugin_storage[k1476DropAudit] = per;
    return EffectResult::kOk;
}

 
 
EffectResult k416_1757_round_end(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1757, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 1757, args,
                     "1757 round_end 布局=[owner,opp]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1, 1757, args,
                     "需要 owner/opp ∈ {0,1}");
    const auto it = ctx->plugin_storage.find(k416PendingBase + owner);
    if (it == ctx->plugin_storage.end()) {
        return EffectResult::kOk;
    }
    const int amount = any_int_or(it->second, 0);
    ctx->plugin_storage.erase(it);
    if (amount <= 0 || !g_core || !g_core->deal_true_damage) {
        return EffectResult::kOk;
    }
    g_core->deal_true_damage(ctx, opp, amount, owner);
    ctx->plugin_storage[k1757PayloadAudit] = amount;
    return EffectResult::kOk;
}

EffectResult effect_1757_immune_true_payload(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1757, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1757, args,
                     "1757 布局=[owner,target,次数,附加真伤]");
    const int owner = args.int_args[0];
    const int counts = args.int_args[2];
    const int dmg = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && counts > 0 && dmg > 0, 1757, args,
                     "需要 owner∈{0,1} 且 次数/真伤>0");
     
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  1757 * 10 + 1,
                         false, EffectScope::ON_STAGE,  counts,
                         1757);
    ctx->getPet(owner).on_stage_storage[k1757RemainKey] = counts;
    ctx->plugin_storage[k1757RemainAudit] = counts;
    ctx->plugin_storage[k416DmgBase + owner] = dmg;    
     
    if (ctx->plugin_storage.count(k416WatchBase + owner)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k416WatchBase + owner] = 1;
    ctx->event_center_.register_watcher(
        EventType::EVENT_ANOMALY_IMMUNED, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
            ElfPet& host = c->getPet(owner);
            const auto it = host.on_stage_storage.find(k1757RemainKey);
            const int remain = it == host.on_stage_storage.end() ? 0 : any_int_or(it->second, 0);
            if (remain <= 0) {
                return;    
            }
            host.on_stage_storage[k1757RemainKey] = remain - 1;
             
            const auto dit = c->plugin_storage.find(k416DmgBase + owner);
            const int dmg = dit == c->plugin_storage.end() ? 0 : any_int_or(dit->second, 0);
            if (dmg <= 0) {
                return;
            }
            const auto pit = c->plugin_storage.find(k416PendingBase + owner);
            const int pending = pit == c->plugin_storage.end() ? 0 : any_int_or(pit->second, 0);
            c->plugin_storage[k416PendingBase + owner] = pending + dmg;
             
            const auto sit = c->plugin_storage.find(k416StampBase + owner);
            const int stamp = sit == c->plugin_storage.end() ? -1 : any_int_or(sit->second, -1);
            if (stamp != c->roundCount) {
                c->plugin_storage[k416StampBase + owner] = c->roundCount;
                register_round_effect(c, State::BATTLE_ROUND_REDUCTION_NEW_ROUND_END, owner, 1757, 1,
                                      {owner, 1 - owner}, &k416_1757_round_end);
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
void k416_arm_attr_window(BattleContext* ctx, int owner, int rounds, bool want_attack,
                          std::function<void(BattleContext*)> act) {
    if (!ctx || owner < 0 || owner > 1 || rounds <= 0 || !act) {
        return;
    }
    const int opp = 1 - owner;
    limited_skill::during(ctx, owner, want_attack ? 1758 : 1759, EventType::EVENT_SKILL_USED,
        rounds, [opp, want_attack, act = std::move(act)](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor == opp && ev.used_attribute != want_attack) act(c);
        });
}

 
 
 
void k416_pp_zero_random_slots(BattleContext* ctx, int target, int actor, int count) {
    if (!ctx || !g_core || !g_core->pp_zero_slot || count <= 0) {
        return;
    }
    ChanceOption slots[] = {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {4, 1}};
    const int n = static_cast<int>(ctx->getPet(target).skills.size());
    const int total = n < 5 ? n : 5;
    for (int i = 0; i < total && i < count; ++i) {
        const auto remaining = std::span<const ChanceOption>(slots + i, total - i);
        const int slot = choose_skill_slot(*ctx, 1758, 0, actor, target, remaining);
        std::iter_swap(slots + i, std::find(slots + i, slots + total, ChanceOption{slot, 1}));
        (void)g_core->pp_zero_slot(ctx, target, slot, actor);
    }
}

 
EffectResult effect_1758_attack_window_pp_sword(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1758, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1758, args,
                     "1758 布局=[owner,target,回合,归零技数,圣剑数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pp_count = args.int_args[3];
    const int swords = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1758,
                     args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(rounds > 0 && pp_count > 0 && swords > 0, 1758, args,
                     "需要 回合/技数/圣剑>0");
    k416_arm_attr_window(ctx, owner, rounds,  true,
                         [owner, opp, pp_count, swords](BattleContext* c) {
                             k416_pp_zero_random_slots(c, opp, owner, pp_count);
                             c->plugin_storage[k1758PpAudit] = pp_count;
                              
                             if (c->plugin_storage.count(1780106 + owner)) return;
                             const int now = std::min(3, sword_count(c, owner) + swords);
                             c->plugin_storage[k416SwordBase + owner] = now;
                             c->plugin_storage[k1758SwordAudit] = now;
                         });
    return EffectResult::kOk;
}

 
EffectResult effect_1759_attr_window_marked_pp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1759, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1759, args,
                     "1759 布局=[owner,target,回合,PP削减]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int pp_down = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner, 1759,
                     args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(rounds > 0 && pp_down > 0, 1759, args, "需要 回合/削减>0");
    k416_arm_attr_window(ctx, owner, rounds,  false,
                         [owner, opp, pp_down](BattleContext* c) {
                             auto it = c->plugin_storage.find(1780100 + owner);
                             if (it == c->plugin_storage.end()) return;
                             int slot = any_int_or(it->second) - 1;
                             if (slot < 0 || slot >= 6 || slot == c->on_stage[opp] ||
                                 c->off_field_stats_protected(opp, slot)) return;
                             auto& p = c->seerRobot[opp].elfPets[slot];
                             if (p.hp <= 0) return;
                             for (auto& sk : p.skills)
                                 if (sk.id > 0 && sk.pp > 0) sk.pp = std::max(0, sk.pp - pp_down);
                             c->plugin_storage[k1759PpAudit] = pp_down;
                         });
    return EffectResult::kOk;
}

 
EffectResult effect_1760_all_up_mark_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1760, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1760, args,
                     "1760 布局=[owner,target,提升]");
    const int owner = args.int_args[0];
    const int up = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && up > 0, 1760, args, "需要 owner∈{0,1} 且提升>0");
    if (!g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int opp = 1 - owner;
    const int slot = on_stage_slot(ctx, opp);
    const bool marked = mark_layers(ctx, opp, slot) > 0;    
    const int delta = marked ? up * 2 : up;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        (void)g_core->stat_change(ctx, owner, i, delta);    
    }
    ctx->plugin_storage[k1760UpAudit] = delta;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1762_lowhp_anomaly_fallback_prio(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1762, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1762, args,
                     "1762 布局=[owner,target,概率,异常码,先制量]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int pct = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int prio = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && target != owner,
                     1762, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(pct > 0 && prio > 0, 1762, args, "需要 概率/先制量>0");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1762, args, "异常码越界（≤43）");
     
    const bool lower = ctx->getPet(owner).hp < ctx->getPet(target).hp;
    bool landed = false;
    if (lower && g_core && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, target, anomaly, random_anomaly_duration(), owner, pct, ChanceSource::Skill);
        landed = anomaly_triggered(r);
    }
    ctx->plugin_storage[k1762LandAudit] = landed ? 1 : 0;
    if (!landed) {
         
        register_next_rounds_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1762, 1,
                                    {owner, target, prio}, &effect_move_right_priority_bonus);
        ctx->plugin_storage[k1762PrioAudit] = prio;
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(519, effect_519_state_heal_window)
SKILL_EFFECT(1720, effect_1720_shield_true_damage)
SKILL_EFFECT(1476, effect_1476_all_drop_lowhp_double)
SKILL_EFFECT(1757, effect_1757_immune_true_payload)
SKILL_EFFECT(1758, effect_1758_attack_window_pp_sword)
SKILL_EFFECT(1759, effect_1759_attr_window_marked_pp)
SKILL_EFFECT(1760, effect_1760_all_up_mark_double)
SKILL_EFFECT(1762, effect_1762_lowhp_anomaly_fallback_prio)
