 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "foe_bound.h"
#include "common.h"

namespace {

 
EffectResult effect_792_first_strike_seal_attack(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 792, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 2, 792, args,
                     "需要 [owner, target]（args_num=0，无切片参数）");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner,
                     792, args, "需要 owner/target ∈ {0,1} 且不同侧");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;    
    }
     
    foe_bound::seal(ctx, owner, 792, SealKind::SEAL_ATTACK, 1, false, ctx->roundCount);
    return EffectResult::kOk;
}

 
EffectResult effect_1284_first_strike_seal_attribute(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1284, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 1284, args,
                     "需要 [owner, target, rounds]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && opp != owner
                         && rounds > 0, 1284, args, "需要 owner/target ∈ {0,1} 且 rounds > 0");
    EFFECT_ARG_GUARD(g_core && g_core->seal_skill, 1284, args, "需要内核原语 seal_skill");
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }
     
    g_core->seal_skill(ctx,  owner,  opp,  1284,
                        true,  false,
                        0,  rounds,  true,
                        -1, EffectScope::ON_STAGE,  false,
                        100,  false);
    return EffectResult::kOk;
}

 
 
 
int g836_selected_carrier_bonus(BattleContext* ctx, int owner, int effect_id) {
    constexpr int kActionSelectSkill = 1;    
    if (!ctx || owner < 0 || owner > 1 || ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return 0;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return 0;
    }
    for (const official_data::SkillEffectRecord& rec :
         skills[static_cast<std::size_t>(slot)].rawEffectRecords) {
        if (rec.effect_id != effect_id) {
            continue;
        }
        if (rec.args.empty()) {
            ctx->report_effect_arg_fault(effect_id, nullptr, 0, "836 切片缺失（args_num=1）");
            return 0;
        }
        return rec.args.front();
    }
    return 0;
}

EffectResult effect_836_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int bonus = g836_selected_carrier_bonus(ctx, owner, 836);
    if (bonus <= 0) {
        return EffectResult::kOk;    
    }
     
    if (ctx->getPet(owner).hp <= ctx->getPet(1 - owner).hp) {
        return EffectResult::kOk;
    }
    ctx->ws.preemptive_level[owner] += bonus;
    return EffectResult::kOk;
}

 
 
constexpr int k836ArmKeyBase = 990551200;    

void carry_836_arm_priority_watcher(BattleContext* ctx, int owner, int skill_slot,
                                    int effect_id) {
    (void)skill_slot;
    (void)effect_id;
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    const int key = k836ArmKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return;
    }
    ctx->plugin_storage[key] = 1;
    Effect e(836, 0, owner, -1, EffectArgs(std::vector<int>{owner}),
             &effect_836_priority_tick);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 836;
    ce->scope_ = EffectScope::TEAM;    
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
}

}   

SKILL_EFFECT(792, effect_792_first_strike_seal_attack)
SKILL_EFFECT(1284, effect_1284_first_strike_seal_attribute)
CARRY_EFFECT(836, carry_836_arm_priority_watcher)
