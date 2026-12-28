 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int k1688AuditBase = 1016880000;    

inline int audit_key(int owner, int slot) { return k1688AuditBase + owner * 16 + slot; }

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

void bump_use_count(BattleContext* ctx, int owner) {
    set_storage_int_local(ctx, audit_key(owner, 8),
                          storage_int_local(ctx, audit_key(owner, 8), 0) + 1);
}

 
 
 
 
 
 
 
 
EffectResult effect_1688_purge_round_drain_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1688, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1688, args,
                     "1688 布局=[owner,opp,denom,pct,anomaly]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int denom = args.int_args[2];
    const int pct = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1688, args, "需要 owner/opp ∈ {0,1}");
    EFFECT_ARG_GUARD(denom > 0, 1688, args, "需要 denom > 0");
    EFFECT_ARG_GUARD(pct >= 0, 1688, args, "需要 pct >= 0（0=恒不触发，合法行参仍消费）");
    EFFECT_ARG_GUARD(is_valid_abnormal_status_id(anomaly), 1688, args,
                     "需要 {2} ∈ [0,43]（AbnormalStatusId 官方面）");

    set_storage_int_local(ctx, audit_key(owner, 0), denom);
    set_storage_int_local(ctx, audit_key(owner, 1), pct);
    set_storage_int_local(ctx, audit_key(owner, 2), anomaly);
    if (!g_core || !g_core->clear_stat_boosts || !g_core->break_round_effects ||
        !g_core->drain_hp || !g_core->apply_anomaly_checked) {
        set_storage_int_local(ctx, audit_key(owner, 9), 2);
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(opp).hp <= 0) {
        set_storage_int_local(ctx, audit_key(owner, 9), 1);
        return EffectResult::kOk;
    }
     
    const int cleared_self = g_core->clear_stat_boosts_as(ctx, owner, owner);
    const int cleared_opp = g_core->clear_stat_boosts(ctx, opp);
    const int prior_epoch = ctx->round_effect_valid_id[owner];
    const BreakResult own_break = g_core->break_round_effects(ctx, owner);
     
    if (prior_epoch != ctx->round_effect_valid_id[owner]) {
        for (const auto& [key, node] : ctx->skills_effects.at(ctx->currentState, owner)) {
            if (node->valid_id_ == prior_epoch && node->isActionOneShot() &&
                node->getRegisteredRound() == ctx->roundCount)
                node->valid_id_ = ctx->round_effect_valid_id[owner];
        }
    }
    const BreakResult opp_break = g_core->break_round_effects(ctx, opp);
    set_storage_int_local(ctx, audit_key(owner, 3), cleared_self);
    set_storage_int_local(ctx, audit_key(owner, 4), cleared_opp);
    set_storage_int_local(ctx, audit_key(owner, 5), static_cast<int>(own_break));
    set_storage_int_local(ctx, audit_key(owner, 6), static_cast<int>(opp_break));
     
    const bool any_success = cleared_self > 0 || cleared_opp > 0 ||
                             own_break == BreakResult::SUCCESS ||
                             opp_break == BreakResult::SUCCESS;
    set_storage_int_local(ctx, audit_key(owner, 7), any_success ? 1 : 0);
    if (!any_success) {
        set_storage_int_local(ctx, audit_key(owner, 10), 0);
        set_storage_int_local(ctx, audit_key(owner, 11), 0);
        bump_use_count(ctx, owner);
        set_storage_int_local(ctx, audit_key(owner, 9), 3);
        return EffectResult::kOk;
    }
     
     
    const int foe_before = ctx->getPet(opp).hp;
    const int self_before = ctx->getPet(owner).hp;
    const DrainHpResult dr = g_core->drain_hp(ctx,  owner,  opp, denom);
    set_storage_int_local(ctx, audit_key(owner, 10), foe_before - ctx->getPet(opp).hp);
    set_storage_int_local(ctx, audit_key(owner, 11), ctx->getPet(owner).hp - self_before);
    set_storage_int_local(ctx, audit_key(owner, 12), static_cast<int>(dr));
     
     
    set_storage_int_local(ctx, audit_key(owner, 13), pct);
    set_storage_int_local(ctx, audit_key(owner, 14), -1);
    if (pct > 0 && ctx->getPet(opp).hp > 0) {
        const ApplyAnomalyResult r = g_core->apply_anomaly_checked(
            ctx, opp, anomaly,  -1, owner, pct, ChanceSource::Skill);
        set_storage_int_local(ctx, audit_key(owner, 14), static_cast<int>(r));
    }
    bump_use_count(ctx, owner);
    set_storage_int_local(ctx, audit_key(owner, 9), 0);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1688, effect_1688_purge_round_drain_anomaly)
