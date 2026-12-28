#include <utils/sbs_rand.h>
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <memory>

namespace {

constexpr int k468FlagBase = 990468000;     
constexpr int k468ArmKeyBase = 990468010;   

 
EffectResult j159_468_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !g_core || !g_core->clear_stat_drops || !a.int_args || a.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int slot = a.int_args[1];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (c->on_stage[owner] != slot) {
        return EffectResult::kOk;    
    }
    bool dropped = false;
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (c->ability_levels[owner][i] < 0) {
            dropped = true;
            break;
        }
    }
    c->plugin_storage[k468FlagBase + owner] = dropped ? 1 : 0;
    if (dropped) {
        (void)g_core->clear_stat_drops(c, owner);    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_468_drop_power_double(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 468, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 468, args,
                     "468 布局=[owner,target]（on_selected 绑定）");
    const int owner = args.int_args[0];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 468, args, "需要 owner ∈ {0,1}");
     
    const int arm_key = k468ArmKeyBase + owner;
    if (ctx->plugin_storage.count(arm_key) == 0) {
        int slot = -1;
        for (int i = 0; i < 6 && slot < 0; ++i) {
            for (const Skills& s : ctx->seerRobot[owner].elfPets[i].skills) {
                if (std::find_if(s.rawEffectRecords.begin(), s.rawEffectRecords.end(),
                                 [](const official_data::SkillEffectRecord& r) {
                                     return r.effect_id == 468;
                                 }) != s.rawEffectRecords.end()) {
                    slot = i;
                    break;
                }
            }
        }
        if (slot >= 0) {
            ctx->plugin_storage[arm_key] = 1;
            Effect e(468, 0, owner, -1, EffectArgs(std::vector<int>{owner, slot}),
                     &j159_468_tick);
            auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_ROUND_START, owner,
                                                          -1, ctx->roundCount);
            ce->source_id_ = 468;
            ce->scope_ = EffectScope::TEAM;    
            ctx->register_skill_effect(State::BATTLE_ROUND_START, owner, std::move(ce));
        }
    }
     
    const auto it = ctx->plugin_storage.find(k468FlagBase + owner);
    if (it != ctx->plugin_storage.end() && any_int_or(it->second) == 1) {
        const int view = ctx->ws.skill_power_view[owner];
        if (view > 0) {
            ctx->ws.skill_power_view[owner] = view * 2;
        }
    }
    return EffectResult::kOk;
}

 
 
EffectResult effect_118_random_power(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 118, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 118, args,
                     "118 布局=[owner,target,下限,上限]");
    const int owner = args.int_args[0];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 118, args, "需要 owner ∈ {0,1}");
     
    EFFECT_ARG_GUARD(lo >= 0 && hi >= lo && hi > 0, 118, args, "需要 0 ≤ 下限 ≤ 上限 且 上限 > 0");
    ctx->ws.skill_power_view[owner] = choose_skill_range(*ctx, 118, 0, owner, args.int_args[1], lo, hi);    
    return EffectResult::kOk;
}

 
EffectResult j159_51_copy_tick(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 1) {
        return EffectResult::kOk;
    }
    const int self = a.int_args[0];
    if (self < 0 || self > 1) {
        return EffectResult::kOk;
    }
    c->ws.battle_attrs[self][NumericalPropertyIndex::PHYSICAL_ATTACK] =
        c->ws.battle_attrs[1 - self][NumericalPropertyIndex::PHYSICAL_ATTACK];
    return EffectResult::kOk;
}

 
 
EffectResult effect_51_copy_attack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 51, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 51, args,
                     "51 布局=[owner,target,回合]");
    const int self = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1 && opp >= 0 && opp <= 1 && self != opp,
                     51, args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 51, args, "需要 回合 > 0");
     
    ctx->ws.battle_attrs[self][NumericalPropertyIndex::PHYSICAL_ATTACK] =
        ctx->ws.battle_attrs[opp][NumericalPropertyIndex::PHYSICAL_ATTACK];
    register_round_effect(ctx, State::BATTLE_ROUND_START, self, 51, rounds, {self},
                          &j159_51_copy_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(468, effect_468_drop_power_double)
SKILL_EFFECT(118, effect_118_random_power)
SKILL_EFFECT(51, effect_51_copy_attack)
