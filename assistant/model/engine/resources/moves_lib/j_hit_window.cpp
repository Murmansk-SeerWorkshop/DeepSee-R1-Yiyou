 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "use_window.h"
#include "../absorb.h"

#include <primitives/battle_primitives.h>
#include <abnormal-system/abnormal-types.h>

namespace {

constexpr int kActionSelectSkill = 1;         
constexpr int k1226Window = 990167200;  
constexpr int k1053LastSeqBase = 990167300;   

int j67_stor(const BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
EffectResult j67_1053_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int anomaly = args.int_args[2];
    const int denom = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || denom <= 0
        || !is_valid_abnormal_status_id(anomaly)) {
        return EffectResult::kOk;
    }
     
     
     
     
     
     
    const int seq_key = k1053LastSeqBase + owner;
    const int cur_seq = ctx->skill_use_seq[opp];
    const int last_seen = j67_stor(ctx, seq_key);
    ctx->plugin_storage[seq_key] = cur_seq;
    if (cur_seq > last_seen && executed_skill_is_attack(ctx, opp)) {
        (void)g_core->apply_anomaly_checked(ctx, opp, anomaly, random_anomaly_duration(), owner,
                                            100, ChanceSource::Skill);
        return EffectResult::kOk;    
    }
    (void)heal_max_hp_fraction(ctx, owner, denom);    
    return EffectResult::kOk;
}

 
 
EffectResult effect_1053_foe_attack_watch(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1053, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1053, args,
                     "1053 布局=[owner,target,回合,异常码,分母]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int denom = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     1053, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && denom > 0 && is_valid_abnormal_status_id(anomaly), 1053,
                     args, "需要 回合/分母>0 且合法异常码");
     
    ctx->plugin_storage[k1053LastSeqBase + owner] = ctx->skill_use_seq[opp];
    register_round_effect(ctx, State::BATTLE_ROUND_END, owner, 1053, rounds,
                          {owner, opp, anomaly, denom}, &j67_1053_tick);
    return EffectResult::kOk;
}

EffectResult j67_1226_round_end_tick(BattleContext* ctx, const EffectArgs& args) {
    const int owner = args.int_args[0];
    if (!ctx->ws.round_taken_attack_damage[owner])
        (void)absorb_hp::take(ctx, owner, 1-owner, args.int_args[1], DamageKind::FIXED);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1226_flat_reduce_not_hit_drain(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1226, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 1226, args,
                     "1226 布局=[owner,target,回合,减量,吸取点]");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int rounds = args.int_args[2];
    const int flat = args.int_args[3];
    const int drain = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && target >= 0 && target <= 1 && owner != target,
                     1226, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0 && flat > 0 && drain > 0, 1226, args,
                     "需要 回合/减量/吸取点 > 0");
    register_window_from_now(ctx, State::BATTLE_OLD_ROUND_END_1, owner, 1226, rounds,
                             {owner, drain}, &j67_1226_round_end_tick);
    auto& state = ctx->getPet(owner).on_stage_storage;
    state[k1226Window + 1] = ctx->round_effect_valid_id[owner];
    state[k1226Window + 2] = flat;
    if (!state.insert_or_assign(k1226Window, ctx->roundCount + rounds).second)
        return EffectResult::kOk;
    ctx->register_damage_effect(
        DamagePhase::REDUCE_FLAT, owner, DamageEffectCategory::MITIGATE,
        [](BattleContext* c, int side) {
            auto& d = c->resolvedDamage;
            if (d.defenderId != side || !d.isRed || d.isDirect || d.final <= 0) return;
            const auto& data = c->getPet(side).on_stage_storage;
            if (!data.count(k1226Window) || c->roundCount >= any_int_or(data.at(k1226Window)) ||
                c->round_effect_valid_id[side] != any_int_or(data.at(k1226Window + 1))) return;
            d.final = std::max(0, d.final - any_int_or(data.at(k1226Window + 2)));
        }, EffectScope::ON_STAGE, BattleCallbackCopy::Audited);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1053, effect_1053_foe_attack_watch)
SKILL_EFFECT(1226, effect_1226_flat_reduce_not_hit_drain)
