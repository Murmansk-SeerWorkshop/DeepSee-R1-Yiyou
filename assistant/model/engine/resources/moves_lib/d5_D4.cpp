 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"
#include "../ade_afa3e96e_star.h"

namespace {

constexpr int kSkillId = 30381;           
constexpr int kCritStep = 20;             
constexpr int kCritCap = 100;             
constexpr int kTriggerPct = 50;           
constexpr int kWrathCharges = 2;          
constexpr int kPriorityBonus = 2;         
constexpr int kBattleLongRounds = 999;    

 
constexpr int kUsesKeyBase = 990109810;      
constexpr int kChargesKeyBase = 990109820;   
constexpr int kArmedKeyBase = 990109830;     

 
 
 
constexpr int kNodeCritArm = 10980301;       
constexpr int kNodePriority = 10980302;      
constexpr int kNodeTriggerFirst = 10980101;  
constexpr int kNodeTriggerSecond = 10980102; 
constexpr int kNodePayloadFirst = 10980201;  
constexpr int kNodePayloadSecond = 10980202; 

int storage_int(BattleContext* ctx, int key) {
    const auto it = ctx->plugin_storage.find(key);
    return it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second);
}

 
bool selected_is_30381(BattleContext* ctx, int owner) {
    constexpr int kActionSelectSkill = 1;    
    if (!ctx || owner < 0 || owner > 1 || ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return false;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return false;
    }
    return skills[static_cast<std::size_t>(slot)].id == kSkillId;
}

 
EffectResult effect_1098_crit_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !selected_is_30381(ctx, owner)) {
        return EffectResult::kOk;
    }
     
    const int uses = storage_int(ctx, kUsesKeyBase + owner);
    ctx->ws.crit_rate_add[owner] =
        static_cast<float>(std::min((uses + 1) * kCritStep, kCritCap));
    return EffectResult::kOk;
}

 
EffectResult effect_1098_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kChargesKeyBase + owner;
    const int charges = storage_int(ctx, key);
    if (charges <= 0 || !selected_skill_is_attack(ctx, owner)) {
        return EffectResult::kOk;    
    }
    ctx->ws.preemptive_level[owner] += kPriorityBonus;
    ctx->plugin_storage[key] = charges - 1;
    return EffectResult::kOk;
}

 
EffectResult effect_1098_trigger(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1 || !used_skill_this_round(ctx, owner)) {
        return EffectResult::kOk;
    }
    if (ctx->getPet(1 - owner).hp <= 0) {
        return EffectResult::kOk;    
    }
    if (!roll_skill_percent(*ctx, 1098, 0, owner, owner, kTriggerPct)) {
        return EffectResult::kOk;
    }
    ctx->declare_extra_action(owner);
    return EffectResult::kOk;
}

 
EffectResult effect_1098_wrath_payload(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const int key = kChargesKeyBase + owner;
    ctx->plugin_storage[key] = storage_int(ctx, key) + kWrathCharges;
    return EffectResult::kOk;
}

 
EffectResult effect_1098_wanhuang_arm(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
    if (ctx->getPet(owner).soulMark.id == 903) {
        for (State st : {State::BATTLE_FIRST_AFTER_ACTION_END,State::BATTLE_SECOND_AFTER_ACTION_END}) {
            Effect e(1098,0,owner,0,EffectArgs({owner}),[](BattleContext* b,const EffectArgs& p){
                star05::arm(b,p.int_args[0],30381);
                return EffectResult::kOk;
            });
            ctx->register_skill_effect(st,owner,std::make_unique<ContinuousEffect>(e,st,owner,1,ctx->roundCount));
        }
        return EffectResult::kOk;
    }
     
    ctx->plugin_storage[kUsesKeyBase + owner] = storage_int(ctx, kUsesKeyBase + owner) + 1;
     
    if (storage_int(ctx, kArmedKeyBase + owner) == 0) {
        register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, kNodeCritArm,
                              kBattleLongRounds, {owner}, &effect_1098_crit_arm);
        register_round_effect(ctx, State::BATTLE_FIRST_MOVE_RIGHT, owner, kNodePriority,
                              kBattleLongRounds, {owner}, &effect_1098_priority_tick);
        ctx->plugin_storage[kArmedKeyBase + owner] = 1;
    }
     
     
     
     
    register_round_effect(ctx, State::BATTLE_FIRST_AFTER_ACTION_END, owner, kNodeTriggerFirst,
                          1, {owner}, &effect_1098_trigger);
    register_round_effect(ctx, State::BATTLE_SECOND_AFTER_ACTION_END, owner, kNodeTriggerSecond,
                          1, {owner}, &effect_1098_trigger);
    register_round_effect(ctx, State::BATTLE_FIRST_EXTRA_ACTION, owner, kNodePayloadFirst,
                          1, {owner}, &effect_1098_wrath_payload);
    register_round_effect(ctx, State::BATTLE_SECOND_EXTRA_ACTION, owner, kNodePayloadSecond,
                          1, {owner}, &effect_1098_wrath_payload);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(1098, effect_1098_wanhuang_arm);
