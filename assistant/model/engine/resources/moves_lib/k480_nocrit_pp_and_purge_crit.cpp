 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

 
constexpr int k1557AuditBase = 1015570000;    
constexpr int k711AuditBase = 1007110000;     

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

 
 
 
int k480_zero_random_slots(BattleContext* ctx, int target, int want, int actor,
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
        const int j = choose_skill_range(*ctx, 1557, 0, actor, target,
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

 
int k480_bucket_acting_side(const BattleContext* ctx) {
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

 
 
 

 
EffectResult k480_1557_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    if (k480_bucket_acting_side(ctx) != self) {
        return EffectResult::kOk;    
    }
     
     
    const bool crit = ctx->crit_happened[self];
    set_storage_int_local(ctx, audit_key_of(k1557AuditBase, self, 1), crit ? 1 : 0);
    if (crit) {
        return EffectResult::kOk;    
    }
    const int mask = k480_zero_random_slots(ctx, opp, slots,  self,
                                            k1557AuditBase, self);
    set_storage_int_local(ctx, audit_key_of(k1557AuditBase, self, 0), mask);
    set_storage_int_local(ctx, audit_key_of(k1557AuditBase, self, 2), ctx->roundCount);
    return EffectResult::kOk;
}

 
EffectResult effect_1557_nocrit_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1557, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1557, args,
                     "1557 布局=[owner,target,槽位]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1557,
                     args, "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k1557AuditBase, self, 3), slots);
     
     
    if (slots < 0) {
        set_storage_int_local(ctx, audit_key_of(k1557AuditBase, self, 9), 2);
        return EffectResult::kOk;
    }
    if (slots == 0) {
        return EffectResult::kOk;
    }
     
    const std::vector<int> payload{self, opp, slots};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(1557, 0, self, -1, EffectArgs(payload), &k480_1557_after_action);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1557;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
 

 
EffectResult k480_must_crit_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.must_crit[owner] = true;
    return EffectResult::kOk;
}

 
EffectResult effect_711_purge_must_crit_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 711, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 711, args,
                     "711 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 711,
                     args, "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k711AuditBase, self, 0), rounds);
     
    if (rounds <= 0) {
        set_storage_int_local(ctx, audit_key_of(k711AuditBase, self, 9), 4);
        return EffectResult::kOk;
    }
     
     
    const int old_watcher = storage_int_local(ctx, audit_key_of(k711AuditBase, self, 7));
    if (old_watcher > 0) {
        ctx->event_center_.remove_watcher(old_watcher);
    }
     
     
    const int start = ctx->roundCount + 1;
    const int expire = start + rounds;
     
     
     
    const int watcher_id = ctx->event_center_.register_watcher(
        EventType::EVENT_STAT_BOOSTS_LOST, self, ctx->roundCount,
         rounds + 1,  false,
        [self, start, expire](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.target != self) {
                return;    
            }
            if (c->roundCount < start || c->roundCount >= expire) {
                set_storage_int_local(c, audit_key_of(k711AuditBase, self, 6),
                                      storage_int_local(c, audit_key_of(k711AuditBase, self, 6)) + 1);
                return;    
            }
            if (ev.stat_loss_kind != 0) {
                set_storage_int_local(c, audit_key_of(k711AuditBase, self, 5),
                                      storage_int_local(c, audit_key_of(k711AuditBase, self, 5)) + 1);
                return;    
            }
            set_storage_int_local(c, audit_key_of(k711AuditBase, self, 1),
                                  storage_int_local(c, audit_key_of(k711AuditBase, self, 1)) + 1);
            set_storage_int_local(c, audit_key_of(k711AuditBase, self, 2), c->roundCount);
             
             
             
            bool event_in_first_action = false;
            switch (c->currentState) {
                case State::BATTLE_FIRST_BEFORE_SKILL_HIT:
                case State::BATTLE_FIRST_ON_SKILL_HIT:
                case State::BATTLE_FIRST_SKILL_EFFECT:
                case State::BATTLE_FIRST_ATTACK_DAMAGE:
                    event_in_first_action = true;
                    break;
                default:
                    break;
            }
            const int first =
                c->preemptive_right == PreemptiveRight::SEER_ROBOT_2 ? 1 : 0;
            if (event_in_first_action && self != first) {
                c->ws.must_crit[self] = true;    
                set_storage_int_local(c, audit_key_of(k711AuditBase, self, 3), 1);
                return;
            }
            register_next_rounds_effect(c, State::BATTLE_ROUND_START, self,  711,
                                         1, {self}, &k480_must_crit_tick);
            set_storage_int_local(c, audit_key_of(k711AuditBase, self, 3), 0);
            set_storage_int_local(c, audit_key_of(k711AuditBase, self, 4),
                                  storage_int_local(c, audit_key_of(k711AuditBase, self, 4)) + 1);
        },
        WatcherScope::ON_STAGE, ctx->watcher_valid_id[self]);
    set_storage_int_local(ctx, audit_key_of(k711AuditBase, self, 7), watcher_id);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1557, effect_1557_nocrit_random_pp_zero)
SKILL_EFFECT(711, effect_711_purge_must_crit_window)
