 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"
#include "ade_d43d5761_carrier.h"

#include <map>
#include <utility>
#include <vector>

namespace {

 
constexpr int k1457AuditBase = 1014570000;    
constexpr int k123AuditBase = 1001230000;     

inline int audit_key_of(int base, int owner, int slot) { return base + owner * 16 + slot; }

int storage_int_local(BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

void set_storage_int_local(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
constexpr int kOfficialCodeToSlot[6] = {0, 2, 1, 3, 4, 5};

 

 
 
int k468_zero_random_slots(BattleContext* ctx, int target, int want, int actor,
                           int audit_base, int owner) {
    if (!g_core || !g_core->pp_zero_slot) {
        set_storage_int_local(ctx, audit_key_of(audit_base, owner, 9), 1);
        return 0;
    }
    int mask = 0;
    int zeroed = 0;
    std::vector<int> pool;
    const int n_slots = static_cast<int>(ctx->getPet(target).skills.size());
    for (int i = 0; i < n_slots; ++i) {
        pool.push_back(i);
    }
    const int n = std::min(want, static_cast<int>(pool.size()));
    for (int i = 0; i < n; ++i) {
        const int j = choose_skill_range(*ctx, 1457, 0, actor, target,
                                         i, static_cast<int>(pool.size()) - 1);
        std::swap(pool[static_cast<std::size_t>(i)], pool[static_cast<std::size_t>(j)]);
        const int slot = pool[static_cast<std::size_t>(i)];
        const int before = ctx->getPet(target).skills[static_cast<std::size_t>(slot)].pp;
        (void)g_core->pp_zero_slot(ctx, target, slot, actor);
        const int after = ctx->getPet(target).skills[static_cast<std::size_t>(slot)].pp;
        set_storage_int_local(ctx, audit_key_of(audit_base, owner, 4),
                              storage_int_local(ctx, audit_key_of(audit_base, owner, 4)) + 1);
        if (after < before) {
            mask |= (1 << slot);
            ++zeroed;
        }
    }
    set_storage_int_local(ctx, audit_key_of(audit_base, owner, 8),
                          storage_int_local(ctx, audit_key_of(audit_base, owner, 8)) + zeroed);
    return mask;
}

 
void k468_1457_fire(BattleContext* ctx, int self, int opp, int chance, int anomaly,
                    int slots, int start_round) {
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 13), start_round);
    bool landed = false;
    int result_code = -1;
    if (g_core && g_core->apply_anomaly_checked) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, anomaly, random_anomaly_duration(), self, chance,
            ChanceSource::Skill);
        result_code = static_cast<int>(r);
        landed = anomaly_triggered(r);
    } else {
        set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 9), 2);
        return;
    }
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 0), landed ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 11), result_code);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 10), anomaly);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 7), chance);
    if (landed) {
         
        set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 1), 0);
        return;
    }
    if (slots <= 0) {
        set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 1), 0);
        return;    
    }
    const int mask = k468_zero_random_slots(ctx, opp, slots,  self,
                                            k1457AuditBase, self);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 5), mask);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 1),
                          mask != 0 ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 3), slots);
}

 
 
 
EffectResult k468_1457_after_action_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 6) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int slots = args.int_args[4];
    const int start_round = args.int_args[5];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
     
     
     
    if (ctx->roundCount < start_round) {
        return EffectResult::kOk;
    }
     
    if (!executed_skill_this_round(ctx, self) || !executed_skill_is_attack(ctx, self)) {
        return EffectResult::kOk;
    }
    k468_1457_fire(ctx, self, opp, chance, anomaly, slots, start_round);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1457_attack_chance_anomaly_or_pp_zero(BattleContext* ctx,
                                                          const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1457, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 1457, args,
                     "1457 布局=[owner,target,回合,%,异常码,项数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    const int slots = args.int_args[5];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1457,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && chance <= 100, 1457, args,
                     "需要 回合>0、概率∈[0,100]（0%=在位消费关闸档）");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1457, args,
                     "需要 异常码 ∈ [0,43]");
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 12), rounds);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 10), anomaly);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 7), chance);
     
     
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 1457)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    set_storage_int_local(ctx, audit_key_of(k1457AuditBase, self, 13), start_round);
     
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, self,  1457, rounds,
                              {self, opp, chance, anomaly, slots, start_round},
                              &k468_1457_after_action_tick);
    }
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_123_damaged_boost_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 123, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 123, args,
                     "123 布局=[owner,target,回合,属性项码,级数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int code = args.int_args[3];
    const int levels = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 123,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && code >= 0 && code <= 5 && levels >= 0, 123, args,
                     "需要 回合>0、属性项码∈[0,5]、级数>=0（0=自然 no-op）");
    set_storage_int_local(ctx, audit_key_of(k123AuditBase, self, 2), rounds);
    set_storage_int_local(ctx, audit_key_of(k123AuditBase, self, 3), code);
    set_storage_int_local(ctx, audit_key_of(k123AuditBase, self, 4), levels);
    set_storage_int_local(ctx, audit_key_of(k123AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k123AuditBase, self, 8)) + 1);
    if (levels <= 0) {
        return EffectResult::kOk;    
    }
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 123)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    set_storage_int_local(ctx, audit_key_of(k123AuditBase, self, 5), start_round);
    set_storage_int_local(ctx, audit_key_of(k123AuditBase, self, 6), start_round + rounds - 1);
     
     
     
     
     
     
     
    const int watcher_handle_key = audit_key_of(k123AuditBase, self, 13);
    std::map<int, int> handles;
    if (const auto it = ctx->plugin_storage.find(watcher_handle_key);
        it != ctx->plugin_storage.end()) {
        if (const auto* m = std::any_cast<std::map<int, int>>(&it->second)) {
            handles = *m;
        }
    }
    const int packed = (code << 16) | (levels & 0xFFFF);
    if (const auto it = handles.find(packed); it != handles.end()) {
        ctx->event_center_.remove_watcher(it->second);
        handles.erase(it);
    }
     
     
     
    const int handle = ctx->event_center_.register_watcher(
        EventType::EVENT_TAKE_DAMAGE,  self,  start_round,
         rounds,  false,
        [self, code, levels, win_lo = start_round, win_hi = start_round + rounds - 1](
            BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;    
            }
            if (ev.amount <= 0) {
                return;    
            }
             
             
             
             
            if (c->roundCount < win_lo || c->roundCount > win_hi) {
                return;
            }
            if (code < 0 || code > 5 || levels <= 0) {
                return;
            }
            if (!g_core || !g_core->stat_change) {
                set_storage_int_local(c, audit_key_of(k123AuditBase, self, 9), 1);
                return;
            }
             
             
            const int slot = kOfficialCodeToSlot[code];
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 7),
                                  storage_int_local(c, audit_key_of(k123AuditBase, self, 7)) + 1);
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 0),
                                  storage_int_local(c, audit_key_of(k123AuditBase, self, 0)) + 1);
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 1), c->roundCount);
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 14), slot);
            int ok_mask = 0, cap_mask = 0, blocked_mask = 0;
            const StatChangeResult r = g_core->stat_change(c, self, slot, levels);
            switch (r) {
                case StatChangeResult::SUCCESS: ok_mask = (1 << slot); break;
                case StatChangeResult::AT_CAP: cap_mask = (1 << slot); break;
                case StatChangeResult::BLOCKED: blocked_mask = (1 << slot); break;
                case StatChangeResult::INVALID_PARAM: break;
            }
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 10), ok_mask);
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 11), cap_mask);
            set_storage_int_local(c, audit_key_of(k123AuditBase, self, 12), blocked_mask);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    handles[packed] = handle;
    ctx->plugin_storage[watcher_handle_key] = std::move(handles);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1457, effect_1457_attack_chance_anomaly_or_pp_zero)
SKILL_EFFECT(123, effect_123_damaged_boost_window)
