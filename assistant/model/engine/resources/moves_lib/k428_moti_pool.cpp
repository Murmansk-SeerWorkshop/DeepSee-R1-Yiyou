 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../absorb.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace {

 
constexpr int k1561AuditBase = 1015610000;
constexpr int k1908AuditBase = 1019080000;
constexpr int k2121AuditBase = 1021210000;
constexpr int k2459AuditBase = 1024590000;

constexpr int k1561ShieldSource = 156100;    
                                             
                                             
inline int key1561(int owner, int slot) { return k1561AuditBase + owner * 16 + slot; }
inline int key1908(int owner, int slot) { return k1908AuditBase + owner * 16 + slot; }
inline int key2121(int owner, int slot) { return k2121AuditBase + owner * 16 + slot; }
inline int key2459(int owner, int slot) { return k2459AuditBase + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    const int* v = std::any_cast<int>(&it->second);
    return v ? *v : def;
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
EffectResult k428_1561_power_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !executed_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    const int charges = storage_int_local(ctx, key1561(owner, 2));
    const int value = storage_int_local(ctx, key1561(owner, 3));
    const int armed_slot = storage_int_local(ctx, key1561(owner, 5), -1);
    if (charges <= 0 || value <= 0 || ctx->on_stage[owner] != armed_slot) {
        return EffectResult::kOk;    
    }
    ctx->ws.skill_power_view[owner] += value;    
    set_storage_int_local(ctx, key1561(owner, 2), charges - 1);
    set_storage_int_local(ctx, key1561(owner, 4),
                          storage_int_local(ctx, key1561(owner, 4)) + 1);
    return EffectResult::kOk;
}

void k428_1561_wire_power_tick(BattleContext* ctx, int owner) {
    if (storage_int_local(ctx, key1561(owner, 7)) == 1) {
        return;    
    }
    set_storage_int_local(ctx, key1561(owner, 7), 1);
    for (const State st :
         {State::BATTLE_FIRST_SKILL_EFFECT, State::BATTLE_SECOND_SKILL_EFFECT}) {
        Effect e(1561, 0, owner,  -1, EffectArgs(std::vector<int>{owner}),
                 &k428_1561_power_tick);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner, -1, ctx->roundCount);
        ce->source_id_ = 1561;
        ce->scope_ = EffectScope::TEAM;    
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
}

 
void k428_1561_arm_break_watcher(BattleContext* ctx, int owner) {
    if (!ctx->getPet(owner).on_stage_storage.emplace(key1561(owner, 6), 1).second) {
        return;    
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SHIELD_BROKEN, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != owner) {
                return;
            }
             
            if (storage_int_local(c, key1561(owner, 1)) != 1) {
                return;
            }
            if (c->getPet(owner).shield_bank_.quantity_of(k1561ShieldSource) > 0) {
                return;    
            }
            set_storage_int_local(c, key1561(owner, 1), 0);
             
            const int counts = storage_int_local(c, key1561(owner, 8));
            const int granted = storage_int_local(c, key1561(owner, 0));
            set_storage_int_local(c, key1561(owner, 2), counts);
            set_storage_int_local(c, key1561(owner, 3), granted);
            set_storage_int_local(c, key1561(owner, 4), 0);
            set_storage_int_local(c, key1561(owner, 5), c->on_stage[owner]);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[owner]);
}

 
 
 
 
EffectResult effect_1561_maxhp_diff_shield_voucher(BattleContext* ctx,
                                                   const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1561, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1561, args,
                     "1561 布局=[owner,target,盾上限,凭证次数]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int cap = args.int_args[2];
    const int counts = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1561, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(cap >= 0 && counts > 0, 1561, args,
                     "需要 盾上限>=0 且 凭证次数>0");
    set_storage_int_local(ctx, key1561(owner, 8), counts);
     
    const int diff = max_hp_of(ctx, owner) - max_hp_of(ctx, opp);
    const int amount = std::min(diff >= 0 ? diff : -diff, cap);
    set_storage_int_local(ctx, key1561(owner, 0), amount);
    if (amount <= 0) {
        set_storage_int_local(ctx, key1561(owner, 1), 0);
        return EffectResult::kOk;
    }
     
     
    const bool was_present = storage_int_local(ctx, key1561(owner, 1)) == 1;
    if (!was_present && storage_int_local(ctx, key1561(owner, 2)) <= 0) {
        set_storage_int_local(ctx, key1561(owner, 2), 0);
        set_storage_int_local(ctx, key1561(owner, 3), 0);
        set_storage_int_local(ctx, key1561(owner, 4), 0);
        set_storage_int_local(ctx, key1561(owner, 5), -1);
    }
     
    auto& bank = ctx->getPet(owner).shield_bank_;
    if (bank.quantity_of(k1561ShieldSource) > 0) {
        bank.refresh_source(k1561ShieldSource, amount);
    } else {
        bank.add( 0, amount, k1561ShieldSource,  0);
    }
    set_storage_int_local(ctx, key1561(owner, 1), 1);
    k428_1561_arm_break_watcher(ctx, owner);
    k428_1561_wire_power_tick(ctx, owner);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_1908_split_percent_damage(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1908, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1908, args,
                     "1908 布局=[owner,target,主概率,主分母,兜底概率,兜底分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int p0 = args.int_args[2];
    const int denom1 = args.int_args[3];
    const int p2 = args.int_args[4];
    const int denom3 = args.int_args[5];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1908, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(denom1 > 0 && denom3 > 0, 1908, args, "需要 两分母 > 0");
    EFFECT_ARG_GUARD(p0 >= 0 && p0 <= 100 && p2 >= 0 && p2 <= 100, 1908, args,
                     "需要 两概率 ∈ [0,100]");
    const int pool = max_hp_of(ctx, owner);
    set_storage_int_local(ctx, key1908(owner, 3), pool);
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key1908(owner, 0), -1);
        set_storage_int_local(ctx, key1908(owner, 1), -1);
        set_storage_int_local(ctx, key1908(owner, 2), 0);
        return EffectResult::kOk;
    }
     
     
    int roll = -1;
    int branch = 0;
    if (p0 >= 100) {
        branch = 1;
    } else if (p0 <= 0 && p2 >= 100) {
        branch = 2;
    } else {
         
        roll = choose_skill_range(*ctx, 1908, 0, owner, opp, 0, 99);
        if (roll < p0) {
            branch = 1;
        } else if (roll < p0 + p2) {
            branch = 2;
        }
    }
    set_storage_int_local(ctx, key1908(owner, 0), roll);
    set_storage_int_local(ctx, key1908(owner, 1), branch);
    if (branch == 0 || !g_core || !g_core->deal_pink_damage) {
        set_storage_int_local(ctx, key1908(owner, 2), 0);
        return EffectResult::kOk;
    }
    const int amount = pool / (branch == 1 ? denom1 : denom3);
    set_storage_int_local(ctx, key1908(owner, 2), amount);
    (void)g_core->deal_pink_damage(ctx, opp, amount, DamageKind::PERCENT_VALUE, owner);
    return EffectResult::kOk;
}

 
 
int k428_2121_attempt_drain(BattleContext* ctx, int owner, int opp, int pct) {
    const int amount = max_hp_of(ctx, opp) * pct / 100;
    return absorb_hp::take(ctx, owner, opp, amount, DamageKind::PERCENT_VALUE).lost;
}

 
EffectResult k428_2121_extend_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int slot = args.int_args[3];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (storage_int_local(ctx, key2121(owner, 2)) != 1) {
        return EffectResult::kOk;    
    }
     
    if (storage_int_local(ctx, key2121(owner, 3)) == ctx->roundCount) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key2121(owner, 3), ctx->roundCount);
     
    if (ctx->getPet(owner).hp <= 0) {
        set_storage_int_local(ctx, key2121(owner, 2), 0);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, key2121(owner, 0), -1);
        set_storage_int_local(ctx, key2121(owner, 1), -1);
        set_storage_int_local(ctx, key2121(owner, 2), 0);
        return EffectResult::kOk;
    }
    const int received = k428_2121_attempt_drain(ctx, owner, opp, pct);
    set_storage_int_local(ctx, key2121(owner, 0), received);
    set_storage_int_local(ctx, key2121(owner, 5),
                          storage_int_local(ctx, key2121(owner, 5)) + 1);
    if (received > 0) {
        set_storage_int_local(ctx, key2121(owner, 1), 1);
        set_storage_int_local(ctx, key2121(owner, 2), 0);    
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, key2121(owner, 1), 0);
     
    {
        const State trigger = State::BATTLE_ROUND_END;
        Effect e(2121, 0, owner, 1, EffectArgs(std::vector<int>{owner, opp, pct, slot}),
                 &k428_2121_extend_tick);
        const int start =
            ctx->round_effect_start_round(owner, 1, EffectWindowKind::NextRounds);
        auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, 1, start);
        ce->source_id_ = 2121;
        ce->scope_ = EffectScope::TEAM;
        ctx->register_skill_effect(trigger, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
EffectResult k428_2121_probe(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int slot = args.int_args[3];
    if (owner < 0 || owner > 1 || pct <= 0) {
        return EffectResult::kOk;
    }
    if (!used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;    
    }
    if (ctx->on_stage[owner] != slot || ctx->getPet(owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (ctx->getPet(opp).hp <= 0) {
         
        set_storage_int_local(ctx, key2121(owner, 0), -1);
        set_storage_int_local(ctx, key2121(owner, 1), -1);
        set_storage_int_local(ctx, key2121(owner, 2), 0);
        return EffectResult::kOk;
    }
    const int received = k428_2121_attempt_drain(ctx, owner, opp, pct);
    set_storage_int_local(ctx, key2121(owner, 0), received);
    set_storage_int_local(ctx, key2121(owner, 5),
                          storage_int_local(ctx, key2121(owner, 5)) + 1);
    if (received > 0) {
        set_storage_int_local(ctx, key2121(owner, 1), 1);
        set_storage_int_local(ctx, key2121(owner, 2), 0);
        return EffectResult::kOk;    
    }
    set_storage_int_local(ctx, key2121(owner, 1), 0);
    set_storage_int_local(ctx, key2121(owner, 2), 1);
    set_storage_int_local(ctx, key2121(owner, 4), slot);
     
    set_storage_int_local(ctx, key2121(owner, 3), ctx->roundCount);
     
    {
        const State trigger = State::BATTLE_ROUND_END;
        Effect e(2121, 0, owner, 1, EffectArgs(std::vector<int>{owner, opp, pct, slot}),
                 &k428_2121_extend_tick);
        const int start =
            ctx->round_effect_start_round(owner, 1, EffectWindowKind::NextRounds);
        auto ce = std::make_unique<ContinuousEffect>(e, trigger, owner, 1, start);
        ce->source_id_ = 2121;
        ce->scope_ = EffectScope::TEAM;
        ctx->register_skill_effect(trigger, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2121_drain_extend(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2121, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2121, args,
                     "2121 布局=[owner,target,吸取比例%]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2121, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(pct > 0, 2121, args, "需要 吸取比例 > 0（0% 吸取=退化死循环，拒）");
     
    set_storage_int_local(ctx, key2121(owner, 2), 0);
    set_storage_int_local(ctx, key2121(owner, 3), -1);
     
     
    const int slot = ctx->on_stage[owner];
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2121, 0, owner, 1,
                 EffectArgs(std::vector<int>{owner, opp, pct, slot}), &k428_2121_probe);
        const int start =
            ctx->round_effect_start_round(owner, 1, EffectWindowKind::InRounds);
        auto ce = std::make_unique<ContinuousEffect>(e, st, owner, 1, start);
        ce->source_id_ = 2121;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_2459_swap_levels_gates(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2459, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 2459, args,
                     "2459 布局=[owner,target,免疫次数,增伤%]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    const int pct = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     2459, args, "需要 owner/target ∈ {0,1} 且不同侧");
    EFFECT_ARG_GUARD(counts > 0, 2459, args, "需要 免疫次数 > 0");
     
     
    int self_lv[BattleContext::kAbilityLevelSlotCount]{};
    int opp_lv[BattleContext::kAbilityLevelSlotCount]{};
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        self_lv[i] = ctx->ability_levels[owner][i];
        opp_lv[i] = ctx->ability_levels[opp][i];
    }
    int swap_cnt = 0;
    int swap_mask = 0;
    if (g_core && g_core->stat_change) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            if (self_lv[i] < opp_lv[i]) {
                (void)g_core->stat_change(ctx, owner, i, opp_lv[i] - self_lv[i]);
                (void)g_core->stat_change(ctx, opp, i, self_lv[i] - opp_lv[i]);
                swap_mask |= (1 << i);
                ++swap_cnt;
            }
        }
    }
    set_storage_int_local(ctx, key2459(owner, 0), swap_cnt);
    set_storage_int_local(ctx, key2459(owner, 1), swap_mask);
     
    bool foe_down = false;
    bool self_up = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[opp][i] < 0) {
            foe_down = true;
        }
        if (ctx->ability_levels[owner][i] > 0) {
            self_up = true;
        }
    }
    set_storage_int_local(ctx, key2459(owner, 2), foe_down ? 1 : 0);
    set_storage_int_local(ctx, key2459(owner, 3), self_up ? 1 : 0);
     
    if (foe_down) {
         
        g_core->seal_skill(ctx, owner, 1 - owner, 2459, false, true, counts, 0,
                           false, -1, EffectScope::ON_STAGE, false, 100, false);
        set_storage_int_local(ctx, key2459(owner, 4), counts);
    }
     
     
    if (self_up) {
        register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 2459,
                                     1, {owner, 1 - owner, pct},
                                    &effect_set_damage_amp);
        set_storage_int_local(ctx, key2459(owner, 5), pct);
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1561, effect_1561_maxhp_diff_shield_voucher)
SKILL_EFFECT(1908, effect_1908_split_percent_damage)
SKILL_EFFECT(2121, effect_2121_drain_extend)
SKILL_EFFECT(2459, effect_2459_swap_levels_gates)
