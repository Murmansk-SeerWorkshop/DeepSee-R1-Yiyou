 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
constexpr int k1565AuditBase = 1015650100;    
constexpr int k1494AuditBase = 1014940000;    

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

 
 
int k458_zero_random_slots(BattleContext* ctx, int target, int want, int actor,
                           int effect_id, int subsite, int audit_base, int owner) {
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
        const int j = choose_skill_range(*ctx, effect_id, subsite, actor, target,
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

 
EffectResult k458_1565_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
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
    const int mask = k458_zero_random_slots(ctx, opp, slots,  self,
                                             1565,  0,
                                            k1565AuditBase, self);
    set_storage_int_local(ctx, audit_key_of(k1565AuditBase, self, 0), mask);
    set_storage_int_local(ctx, audit_key_of(k1565AuditBase, self, 1),
                          storage_int_local(ctx, audit_key_of(k1565AuditBase, self, 1)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1565AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1565AuditBase, self, 3), slots);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1565_round_end_random_pp_zero(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1565, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1565, args,
                     "1565 布局=[owner,target,回合,槽位]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int slots = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1565,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 1565, args, "需要 回合 > 0");
    if (slots <= 0) {
        return EffectResult::kOk;    
    }
     
     
    const EffectWindowKind wk = (g_core && g_core->effect_window_kind)
        ? g_core->effect_window_kind( 1565)
        : EffectWindowKind::InRounds;
    const int start_round = ctx->round_effect_start_round(self, rounds, wk);
    register_round_effect(ctx, State::BATTLE_ROUND_END, self,  1565, rounds,
                          {self, opp, slots, start_round}, &k458_1565_round_end_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1494_full_hp_chance_random_pp_zero(BattleContext* ctx,
                                                       const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1494, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1494, args,
                     "1494 布局=[owner,target,%,槽位]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int pct = args.int_args[2];
    const int slots = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1494,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(pct >= 0 && pct <= 100, 1494, args, "需要 概率 ∈ [0,100]");
     
     
    const bool full = ctx->getPet(self).hp >= max_hp_of(ctx, self);
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 1), full ? 1 : 0);
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 3), pct);
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 5), slots);
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 2), 0);
    if (!full || slots <= 0) {
        return EffectResult::kOk;
    }
     
     
    const bool hit = roll_skill_percent(*ctx, 1494, 0, self, opp, pct);
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 2), hit ? 1 : 0);
    if (!hit) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 6)) + 1);
    const int mask = k458_zero_random_slots(ctx, opp, slots,  self,
                                             1494,  1,
                                            k1494AuditBase, self);
    set_storage_int_local(ctx, audit_key_of(k1494AuditBase, self, 0), mask);
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1565, effect_1565_round_end_random_pp_zero)
SKILL_EFFECT(1494, effect_1494_full_hp_chance_random_pp_zero)
