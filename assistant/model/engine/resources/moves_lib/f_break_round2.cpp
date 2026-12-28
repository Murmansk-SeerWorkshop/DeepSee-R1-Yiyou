 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "limited_skill.h"

namespace {

 
EffectResult effect_950_miss_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int opp = args.int_args[1];
    if (opp < 0 || opp > 1) {
        return EffectResult::kOk;
    }
    ctx->ws.hit_rate_mod[opp] = 0.0f;    
    return EffectResult::kOk;
}

 
EffectResult effect_950_break_then_miss_window(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
     
     
     
    ctx->ws.count_round_slots(owner, -1);
    ctx->ws.hit_rate_mod[opp] = 0.0f;
    ctx->ws.count_round_slots(owner, 1);
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 950, rounds,
                          {owner, opp}, &effect_950_miss_tick);
    return EffectResult::kOk;
}

 
 
EffectResult effect_789_damage_up_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    amp_extra(ctx, owner, 100);
    return EffectResult::kOk;
}

 
EffectResult effect_789_break_then_damage_double(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3 || !g_core
        || !g_core->break_round_effects) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || rounds <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
    register_next_rounds_effect(ctx, State::BATTLE_ROUND_START, owner, 789, rounds,
                                {owner, opp}, &effect_789_damage_up_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_1036_break_then_attack_fixed(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4 || !g_core
        || !g_core->break_round_effects || !g_core->fixed_damage) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int count = args.int_args[2];
    const int fixed = args.int_args[3];
    if (owner < 0 || owner > 1 || opp < 0 || opp > 1 || count <= 0 || fixed <= 0) {
        return EffectResult::kOk;
    }
    if (g_core->break_round_effects(ctx, opp) != BreakResult::SUCCESS) {
        return EffectResult::kOk;    
    }
     
    constexpr int key = 990103600;
    ctx->getPet(owner).on_stage_storage[key] = count;
    limited_skill::watch(ctx, owner, 1036, EventType::EVENT_HIT, WatcherScope::ON_STAGE, 0,
        [owner, opp, fixed, key](BattleContext* c, const BattleEvent& ev) {
            if (ev.actor != owner || !executed_skill_is_attack(c, owner)) return false;
            auto& storage = c->getPet(owner).on_stage_storage;
            auto it = storage.find(key);
            if (it == storage.end()) return true;
            const int left = any_int_or(it->second);
            if (left <= 1) storage.erase(it);
            else it->second = left - 1;
            if (left > 0) g_core->fixed_damage(c, opp, fixed);
            return left <= 1;
        });
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(950, effect_950_break_then_miss_window)
SKILL_EFFECT(789, effect_789_break_then_damage_double)
SKILL_EFFECT(1036, effect_1036_break_then_attack_fixed)

STATE_DISPLAY(990103600, "攻击附加固伤剩余次数", "int")
