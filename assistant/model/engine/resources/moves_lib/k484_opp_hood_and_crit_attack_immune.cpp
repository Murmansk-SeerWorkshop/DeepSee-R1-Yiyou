 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <utility>
#include <vector>

namespace {

 
constexpr int k1939AuditBase = 1019390100;    
constexpr int k2334AuditBase = 1023340000;    
constexpr int kSourceHood = 1939;             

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

 

 
 
EffectResult effect_1939_hood_to_opponent(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1939, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1939, args,
                     "1939 布局=[owner,target,点数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int points = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1939,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(points >= 0, 1939, args, "需要 点数>=0（0=自然 no-op）");
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 6),
                          storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 6)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 1), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 2), points);
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 3), opp);
    if (points <= 0) {
        return EffectResult::kOk;    
    }
    const int before = ctx->getPet(opp).hood_bank_.quantity_of( kSourceHood);
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 7), before);
     
    ctx->getPet(opp).hood_bank_.add( 0, points,  kSourceHood,
                                     0);
    const int after = ctx->getPet(opp).hood_bank_.quantity_of( kSourceHood);
    if (after == before) {
        set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 9), 1);    
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 0),
                          storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 0)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 5),
                          storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 5)) + after - before);
    set_storage_int_local(ctx, audit_key_of(k1939AuditBase, self, 4), after);
    return EffectResult::kOk;
}

 

 
int k484_bucket_acting_side(const BattleContext* ctx) {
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

 
 
 
EffectResult k484_2334_grant_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    g_core->seal_skill(ctx, self, 1 - self, 2334, false, true, 0, rounds,
                       true, -1, EffectScope::ON_STAGE, false, 100, false);
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 5),
                          storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 5)) + 1);
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 6), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 3), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 4),
                          ctx->roundCount + rounds - 1);
    return EffectResult::kOk;
}

 
 
EffectResult k484_2334_after_action(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (k484_bucket_acting_side(ctx) != self) {
        return EffectResult::kOk;    
    }
     
     
    const bool crit = ctx->crit_happened[self];
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 1), crit ? 1 : 0);
    if (!crit) {
        return EffectResult::kOk;    
    }
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 7),
                          storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 7)) + 1);
     
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, self,  2334,
                                 1, {self, opp, rounds}, &k484_2334_grant_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_2334_crit_attack_immune_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2334, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2334, args,
                     "2334 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2334,
                     args, "需要 owner/target ∈ {0,1}");
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 0), rounds);
    set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 8)) + 1);
     
     
    if (rounds <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2334AuditBase, self, 9), 1);
        return EffectResult::kOk;
    }
     
    const std::vector<int> payload{self, opp, rounds};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(2334, 0, self, -1, EffectArgs(payload), &k484_2334_after_action);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 2334;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

 
SKILL_EFFECT(1939, effect_1939_hood_to_opponent)
SKILL_EFFECT(2334, effect_2334_crit_attack_immune_window)
