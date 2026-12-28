 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <array>

namespace {

 
constexpr int k2075AuditBase = 1020750000;    
constexpr int k1804AuditBase = 1018040000;    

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

 

 
 
EffectResult effect_2075_undeathed_bridge(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp || rounds <= 0) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key_of(k2075AuditBase, self, 0), 0);
        return EffectResult::kOk;
    }
     
     
     
     
     
     
    ctx->rule_center_.grant_immune( opp,
                                    static_cast<int>(ImmunityType::STAT_DROP_LOCK),
                                    coverage_all(),
                                    0,
                                    rounds,
                                    ctx->roundCount + 1,
                                    0,
                                    false,
                                    EffectScope::ON_STAGE,
                                    -1,
                                    0,
                                    2075);
    set_storage_int_local(ctx, audit_key_of(k2075AuditBase, self, 0), 1);
    set_storage_int_local(ctx, audit_key_of(k2075AuditBase, self, 2), ctx->roundCount);
    set_storage_int_local(ctx, audit_key_of(k2075AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k2075AuditBase, self, 8)) + 1);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_2075_undeathed_drop_lock(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 2075, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 2075, args,
                     "2075 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 2075,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    EFFECT_ARG_GUARD(rounds > 0, 2075, args, "需要 回合>0");
    set_storage_int_local(ctx, audit_key_of(k2075AuditBase, self, 1), rounds);
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(2075, 0, self,  0, EffectArgs(std::vector<int>{self, opp, rounds}),
                 &effect_2075_undeathed_bridge);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 2075;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 

 
 
EffectResult effect_1804_view_restore(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
    const int pend_key = audit_key_of(k1804AuditBase, self, 13);
    if (storage_int_local(ctx, pend_key) != 1) {
        return EffectResult::kOk;    
    }
    const int mask = storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 4));
    const auto snap_it = ctx->plugin_storage.find(audit_key_of(k1804AuditBase, self, 12));
    if (const auto* snap = std::any_cast<std::array<int, 6>>(&snap_it->second)) {
        for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
            if (mask & (1 << i)) {
                ctx->ws.view_levels[opp][i] = (*snap)[i];    
            }
        }
    }
    ctx->plugin_storage.erase(pend_key);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1804_on_skill_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    if (self < 0 || self > 1 || opp < 0 || opp > 1 || self == opp) {
        return EffectResult::kOk;
    }
     
     
    if (ctx->ws.skill_type_view[self] == static_cast<int>(SkillType::Attribute)) {
        return EffectResult::kOk;
    }
     
    const int cnt_key = audit_key_of(k1804AuditBase, self, 0);
    const int epoch_key = audit_key_of(k1804AuditBase, self, 1);
    if (storage_int_local(ctx, epoch_key) != ctx->round_effect_valid_id[self]) {
        ctx->plugin_storage.erase(cnt_key);
        return EffectResult::kOk;
    }
     
    const int remain = storage_int_local(ctx, cnt_key);
    if (remain <= 0) {
        return EffectResult::kOk;
    }
    set_storage_int_local(ctx, cnt_key, remain - 1);
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 3),
                          storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 3)) + 1);
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 5), ctx->roundCount);
     
     
    int mask = 0;
    std::array<int, 6> snap{};
    auto& view = ctx->ws.view_levels[opp];
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (view[i] > 0) {
            snap[i] = view[i];
            view[i] = -view[i];
            mask |= (1 << i);
        }
    }
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 4), mask);
    if (mask != 0) {
        ctx->plugin_storage[audit_key_of(k1804AuditBase, self, 12)] = snap;
        set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 13), 1);
    }
     
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect e(1804, 0, self,  0, EffectArgs(std::vector<int>{self, opp}),
                 &effect_1804_view_restore);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 1804;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_1804_boost_view_invert(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1804, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1804, args,
                     "1804 布局=[owner,target,次数]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int counts = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp, 1804,
                     args, "需要 owner/target ∈ {0,1} 且相异");
    EFFECT_ARG_GUARD(counts > 0, 1804, args, "需要 次数>0");
     
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 0), counts);
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 1),
                          ctx->round_effect_valid_id[self]);
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 2), counts);
    set_storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 8),
                          storage_int_local(ctx, audit_key_of(k1804AuditBase, self, 8)) + 1);
     
     
     
    for (const State st : {State::BATTLE_FIRST_ON_SKILL_HIT, State::BATTLE_SECOND_ON_SKILL_HIT}) {
        Effect e(1804, 0, self,  0, EffectArgs(std::vector<int>{self, opp}),
                 &effect_1804_on_skill_hit);
        auto ce = std::make_unique<ContinuousEffect>(e, st, self,  -1,
                                                     ctx->roundCount);
        ce->source_id_ = 1804;
        ctx->register_skill_effect(st, self, std::move(ce));
    }
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(2075, effect_2075_undeathed_drop_lock);
SKILL_EFFECT(1804, effect_1804_boost_view_invert);
