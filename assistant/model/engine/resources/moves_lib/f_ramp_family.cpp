 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kActionSelectSkill = 1;    

constexpr int k1443KeyBase = 990544300;        
constexpr int k482ArmKeyBase = 990548200;      
constexpr int k782ChanceKeyBase = 990548300;   
constexpr int k782UsesKeyBase = 990578200;     

 
 
const official_data::SkillEffectRecord* selected_skill_effect_record(BattleContext* ctx,
                                                                     int owner, int effect_id) {
    if (!ctx || owner < 0 || owner > 1 || ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return nullptr;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return nullptr;
    }
    for (const official_data::SkillEffectRecord& rec :
         skills[static_cast<std::size_t>(slot)].rawEffectRecords) {
        if (rec.effect_id == effect_id) {
            return &rec;
        }
    }
    return nullptr;
}

 
 
 
EffectResult effect_782_rising_anomaly(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 782, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 6, 782, args,
                     "782 布局=[owner,target,chance,anomaly,step,cap]（int_count>=6）");
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    const int base_chance = args.int_args[2];
    const int anomaly = args.int_args[3];
    const int step = args.int_args[4];
    const int cap = args.int_args[5];
    if (owner < 0 || owner > 1 || target < 0 || target > 1 || base_chance < 0 || step <= 0
        || cap <= 0 || !is_valid_abnormal_status_id(anomaly) || !g_core
        || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
     
    const int slot = ctx->executing_skill_slot(owner);
    const int skill_id = (slot >= 0 && slot < 5)
                             ? ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id
                             : 0;
    const int key = k782UsesKeyBase + owner * 40000 + (skill_id % 40000);
    const auto it = ctx->plugin_storage.find(key);
    const int uses = (it == ctx->plugin_storage.end() ? 0 : any_int_or(it->second)) + 1;
    ctx->plugin_storage[key] = uses;
    const int chance = std::min(base_chance + (uses - 1) * step, cap);    
    ctx->plugin_storage[k782ChanceKeyBase + owner] = chance;              
    g_core->apply_anomaly_checked(ctx, target, anomaly, random_anomaly_duration(), owner,
                                  chance, ChanceSource::Skill);
    return EffectResult::kOk;
}

 
 
EffectResult effect_1443_combo_power_ramp(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 1443, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 1443, args,
                     "1443 布局=[owner,target,step,cap]（int_count>=4）");
    const int owner = args.int_args[0];
    const int step = args.int_args[2];
    const int cap = args.int_args[3];
    if (owner < 0 || owner > 1 || step <= 0 || cap <= 0) {
        return EffectResult::kOk;
    }
    const int slot = ctx->executing_skill_slot(owner);
    if (slot < 0 || slot >= 5) {
        return EffectResult::kOk;
    }
    const int skill_id = ctx->getPet(owner).skills[static_cast<std::size_t>(slot)].id;
    if (skill_id <= 0) {
        return EffectResult::kOk;
    }
    const int kLastKey = k1443KeyBase + owner * 3;
    const int seq_now = ctx->skill_use_seq[owner];
    int last_seq = -1;
    int last_skill = -1;
    int count = 0;
    if (ctx->plugin_storage.count(kLastKey)) {
        last_seq = any_int_or(ctx->plugin_storage[kLastKey]);
        last_skill = any_int_or(ctx->plugin_storage[kLastKey + 1]);
        count = any_int_or(ctx->plugin_storage[kLastKey + 2]);
    }
    const bool consecutive =
        (last_seq >= 0 && seq_now == last_seq + 1 && last_skill == skill_id);
    count = consecutive ? count + 1 : 1;
    ctx->plugin_storage[kLastKey] = seq_now;
    ctx->plugin_storage[kLastKey + 1] = skill_id;
    ctx->plugin_storage[kLastKey + 2] = count;
    const int pct = std::min((count - 1) * step, cap);    
    auto& view = ctx->ws.skill_power_view[owner];
    if (pct > 0 && view.value > 0) {
        const int bonus = view.value * pct / 100;
        view = view.value + bonus;    
    }
    return EffectResult::kOk;
}

 
EffectResult effect_482_priority_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 1) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    const official_data::SkillEffectRecord* rec =
        selected_skill_effect_record(ctx, owner, 482);
    if (!rec || rec->args.size() < 2) {
        return EffectResult::kOk;    
    }
    const int chance = rec->args[0];
    const int bonus = rec->args[1];
    if (chance <= 0 || bonus == 0) {
        return EffectResult::kOk;
    }
    if (roll_skill_percent(*ctx, 482, 0, owner, owner, chance)) {
        ctx->ws.preemptive_level[owner] += bonus;
    }
    return EffectResult::kOk;
}

 
void carry_482_arm_priority_watcher(BattleContext* ctx, int owner, int skill_slot,
                                    int effect_id) {
    (void)skill_slot;
    (void)effect_id;
    if (!ctx || owner < 0 || owner > 1) {
        return;
    }
    const int key = k482ArmKeyBase + owner;
    if (ctx->plugin_storage.count(key)) {
        return;    
    }
    ctx->plugin_storage[key] = 1;
    Effect e(482, 0, owner, -1, EffectArgs(std::vector<int>{owner}), &effect_482_priority_tick);
    auto ce = std::make_unique<ContinuousEffect>(e, State::BATTLE_FIRST_MOVE_RIGHT, owner,
                                                  -1, ctx->roundCount);
    ce->source_id_ = 482;
    ce->scope_ = EffectScope::TEAM;    
    ctx->register_skill_effect(State::BATTLE_FIRST_MOVE_RIGHT, owner, std::move(ce));
}

}   

SKILL_EFFECT(782, effect_782_rising_anomaly);
SKILL_EFFECT(1443, effect_1443_combo_power_ramp);
CARRY_EFFECT(482, carry_482_arm_priority_watcher);
