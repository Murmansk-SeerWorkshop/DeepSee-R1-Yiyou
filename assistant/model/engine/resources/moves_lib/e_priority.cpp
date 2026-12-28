 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kActionSelectSkill = 1;         
constexpr int k828ArmedKeyBase = 990082800;   
constexpr int k1080ArmedKeyBase = 990108000;  
constexpr int k1080LastRoundBase = 1080000;   

 
bool selected_skill_has_effect(BattleContext* ctx, int owner, int effect_id) {
    if (!ctx || owner < 0 || owner > 1 || ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return false;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return false;
    }
    for (const official_data::SkillEffectRecord& rec :
         skills[static_cast<std::size_t>(slot)].rawEffectRecords) {
        if (rec.effect_id == effect_id) {
            return true;
        }
    }
    return false;
}

bool has_any_positive_boost(BattleContext* ctx, int owner) {
    for (int i = 0; i < BattleContext::kAbilityLevelSlotCount; ++i) {
        if (ctx->ability_levels[owner][i] > 0) {
            return true;
        }
    }
    return false;
}

int storage_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
EffectResult effect_828_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !selected_skill_has_effect(ctx, owner, 828)) {
        return EffectResult::kOk;
    }
    if (has_any_positive_boost(ctx, owner)) {
        ctx->ws.preemptive_level[owner] += 1;
    }
    return EffectResult::kOk;
}

 
void carry_828(BattleContext* ctx, int owner, int, int id) {
    if (!ctx->plugin_storage.try_emplace(k828ArmedKeyBase+owner,1).second) return;
    constexpr auto st=State::BATTLE_FIRST_MOVE_RIGHT;
    Effect e(id,0,owner,-1,EffectArgs(std::vector<int>{owner}),effect_828_priority_tick);
    auto ce=std::make_unique<ContinuousEffect>(e,st,owner,-1,ctx->roundCount);
    ce->source_id_=id;
    ce->scope_=EffectScope::TEAM;
    ctx->register_skill_effect(st,owner,std::move(ce));
}

 
EffectResult effect_1080_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !selected_skill_has_effect(ctx, owner, 1080)) {
        return EffectResult::kOk;    
    }
    const int key = k1080LastRoundBase + owner;
    const int last = storage_int(ctx, key);
    if (last >= ctx->roundCount - 1) {    
        ctx->ws.preemptive_level[owner] += 1;
    }
    ctx->plugin_storage[key] = ctx->roundCount;
    return EffectResult::kOk;
}

 
 
EffectResult effect_1080_consecutive_priority(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[k1080LastRoundBase + owner] = ctx->roundCount;    
    const int key = k1080ArmedKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return EffectResult::kOk;
    }
    ctx->plugin_storage[key] = 1;
    register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, 1080,
                           999, {owner}, &effect_1080_priority_tick);
    return EffectResult::kOk;
}

 
EffectResult effect_523_bitmap_boost_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8 || !g_core || !g_core->stat_change) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
     
     
     
    for (int i = 0; i < 6; ++i) {    
        const int steps = args.int_args[2 + i];
        if (steps > 0) {
             
            constexpr int stat[] = {0, 2, 1, 3, 4, 5};
            g_core->stat_change(ctx, owner, stat[i], steps);
        }
    }
    return EffectResult::kOk;
}

 
EffectResult effect_523_after_attack_boost(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 8) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    for (State st : {State::BATTLE_FIRST_AFTER_ACTION, State::BATTLE_SECOND_AFTER_ACTION}) {
        register_round_effect(ctx, st, owner, 523,  1,
                              {owner, target, args.int_args[2], args.int_args[3],
                               args.int_args[4], args.int_args[5], args.int_args[6],
                               args.int_args[7]},
                              &effect_523_bitmap_boost_tick);
    }
    return EffectResult::kOk;
}

}   

 
CARRY_EFFECT(828, carry_828);
SKILL_EFFECT(1080, effect_1080_consecutive_priority);
SKILL_EFFECT(523, effect_523_after_attack_boost);
