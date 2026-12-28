 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1618AuditBase = 1016180000;    
constexpr int k512AuditBase = 1015120000;     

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

 
 
int k476_zero_random_slots(BattleContext* ctx, int target, int want, int actor,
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
        const int j = choose_skill_range(*ctx, 1618, 0, actor, target,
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

 
EffectResult k476_1618_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
     
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int slots = args.int_args[2];
    const int start_round = args.int_args[3];
     
     
     
     
     
    if (ctx->roundCount < start_round) {
        return EffectResult::kOk;
    }
    const int mask = k476_zero_random_slots(ctx, opp, slots,  self,
                                            k1618AuditBase, self);
    set_storage_int_local(ctx, audit_key_of(k1618AuditBase, self, 0), mask);
    set_storage_int_local(ctx, audit_key_of(k1618AuditBase, self, 1),
                          storage_int_local(ctx, audit_key_of(k1618AuditBase, self, 1)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1618AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1618AuditBase, self, 3), slots);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1618_round_end_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1618, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1618, args,
                     "1618 布局=[owner,target,回合,槽位]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int slots = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1618,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1618, args, "需要 回合 > 0");
    if (slots <= 0) {
        return EffectResult::kOk;    
    }
     
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 1618)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    register_round_effect(ctx, State::BATTLE_ROUND_END, self,  1618, rounds,
                          {self, opp, slots, start_round}, &k476_1618_round_end_tick);
    return EffectResult::kOk;
}

 
 
 
 
constexpr int k476_512_StatMap[6] = {0, 2, 1, 3, 4, 5};
 
constexpr int k476_512_DoubleChance = 40;

EffectResult effect_512_self_boost_chance_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 512, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 8, 512, args,
                     "512 布局=[owner,target,攻,防,特攻,特防,速,命]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 512,
                     args, "需要 owner/target ∈ {0,1}");
     
    int deltas[6];
    for (int i = 0; i < 6; ++i) {
        deltas[i] = args.int_args[2 + i];
        set_storage_int_local(ctx, audit_key_of(k512AuditBase, self, 5 + i), deltas[i]);
    }
    set_storage_int_local(ctx, audit_key_of(k512AuditBase, self, 2),
                          storage_int_local(ctx, audit_key_of(k512AuditBase, self, 2)) + 1);
    if (!g_core || !g_core->stat_change) {
        set_storage_int_local(ctx, audit_key_of(k512AuditBase, self, 4), 1);
        return EffectResult::kOk;
    }
     
     
    int changed_mask = 0;
    for (int i = 0; i < 6; ++i) {
        if (deltas[i] == 0) {
            continue;
        }
        const int slot = k476_512_StatMap[i];
        if (g_core->stat_change(ctx, self, slot, deltas[i]) == StatChangeResult::SUCCESS) {
            changed_mask |= (1 << slot);
        }
    }
     
     
    const bool doubled = roll_skill_percent(*ctx, 512, 0, self, self, k476_512_DoubleChance);
    set_storage_int_local(ctx, audit_key_of(k512AuditBase, self, 0), doubled ? 1 : 0);
    if (doubled) {
        set_storage_int_local(ctx, audit_key_of(k512AuditBase, self, 3),
                              storage_int_local(ctx, audit_key_of(k512AuditBase, self, 3)) + 1);
        for (int i = 0; i < 6; ++i) {
            if (deltas[i] == 0) {
                continue;
            }
            if (g_core->stat_change(ctx, self, k476_512_StatMap[i],
                                    deltas[i]) == StatChangeResult::SUCCESS) {
                changed_mask |= (1 << k476_512_StatMap[i]);
            }
        }
    }
    set_storage_int_local(ctx, audit_key_of(k512AuditBase, self, 1), changed_mask);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1618, effect_1618_round_end_random_pp_zero)
SKILL_EFFECT(512, effect_512_self_boost_chance_double)
