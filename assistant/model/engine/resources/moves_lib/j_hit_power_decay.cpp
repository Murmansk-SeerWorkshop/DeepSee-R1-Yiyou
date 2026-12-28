 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <algorithm>

namespace {

constexpr int k810StoreBase = 990810000;    

 
int j233_bucket_acting_side(const BattleContext* ctx) {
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

 
EffectResult j233_810_hit_probe(BattleContext* c, const EffectArgs& a) {
    if (!c || !a.int_args || a.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = a.int_args[0];
    const int skill_id = a.int_args[2];
    if (owner < 0 || owner > 1 || skill_id < 0) {
        return EffectResult::kOk;
    }
    if (j233_bucket_acting_side(c) != owner) {
        return EffectResult::kOk;    
    }
    if (c->ws.skill_exec_result[owner] != SkillExecResult::HIT) {
        return EffectResult::kOk;    
    }
    auto& store = c->getPet(owner).on_stage_storage;    
    const int key = k810StoreBase + owner * 100000 + skill_id;
    const int uses = store.count(key) ? any_int_or(store[key]) : 0;
    store[key] = uses + 1;
    return EffectResult::kOk;
}

}   

 
 
EffectResult effect_810_hit_power_decay(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 810, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 810, args,
                     "810 布局=[owner,target,decay]");
    const int owner = args.int_args[0];
    const int decay = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 810, args, "owner 越界");
    const int slot = ctx->executing_skill_slot(owner);
    EFFECT_ARG_GUARD(slot >= 0 && slot < 5, 810, args, "执行技能槽位未知");
    const int skill_id = ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id;
    EFFECT_ARG_GUARD(skill_id >= 0, 810, args, "执行技能 id 未知");

    auto& store = ctx->getPet(owner).on_stage_storage;    
    const int key = k810StoreBase + owner * 100000 + skill_id;
    const int uses = store.count(key) ? any_int_or(store[key]) : 0;
    if (uses > 0 && decay > 0) {
         
        const int cur = static_cast<int>(ctx->ws.skill_power_view[owner]);
        ctx->ws.skill_power_view[owner] = std::max(0, cur - decay * uses);
    }
     
    const std::vector<int> payload{owner, 1 - owner, skill_id};
    for (const State st :
         {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        Effect probe(810, 0, owner, -1, EffectArgs(payload), &j233_810_hit_probe);
        auto ce = std::make_unique<ContinuousEffect>(probe, st, owner,  1,
                                                     ctx->roundCount);
        ce->source_id_ = 810;
        ctx->register_skill_effect(st, owner, std::move(ce));
    }
    return EffectResult::kOk;
}

SKILL_EFFECT(810, effect_810_hit_power_decay)
