 
 
 
#include "common.h"

namespace {

 
 
 
 
constexpr int kSixStatsInitialized = 2260019;
void soulmark_2260_stat_half_patch(BattleContext* ctx, int side, int slot) {
    if (!ctx || side < 0 || side > 1 || slot < 0 || slot >= 6) {
        return;
    }
     
     
    ElfPet& pet = ctx->seerRobot[side].elfPets[slot];
    long long sum = 0;
    for (int i = 0; i <= static_cast<int>(NumericalPropertyIndex::HP); ++i) {
        sum += pet.numericalProperties[static_cast<NumericalPropertyIndex>(i)];
    }
    const int half = static_cast<int>(sum / 2);
     
     
    pet.soulmark_storage[kSixStatsInitialized] = true;
    pet.numericalBase[NumericalPropertyIndex::HP] = half;
    for (int i = 0; i <= static_cast<int>(NumericalPropertyIndex::HP); ++i) {
        pet.numericalProperties[static_cast<NumericalPropertyIndex>(i)] = half;
    }
}

void arm_invalid_use_watcher(BattleContext* ctx, int owner);

 
 
constexpr int kPendingBreak = 2260020;
EffectResult remember_unseen(BattleContext* c,const EffectArgs& a) {
    int s=resolve_owner_from_args(c,a);
    auto& p=c->getPet(s);
    if (p.soulMark.id!=2260 || p.hp<=0 ||
        c->skill_use_seq[s]>c->ws.skill_use_seq_round_start[s] ||
        std::ranges::none_of(c->ability_levels[1-s],[](int v){return v>0;})) return EffectResult::kOk;
    bool hidden=false;
    for(const auto& m:p.skills) {
        hidden |= m.id<=0;
        if (m.id==28781) return EffectResult::kOk;
    }
    if(hidden)p.on_stage_storage[kPendingBreak]=c->roundCount+1;
    return EffectResult::kOk;
}
EffectResult confirm_unseen(BattleContext* c,const EffectArgs& a) {
    int s=resolve_owner_from_args(c,a);
    auto& p=c->getPet(s);
    auto it=p.on_stage_storage.find(kPendingBreak);
    if(it==p.on_stage_storage.end())return EffectResult::kOk;
    int round=any_int_or(it->second);
    p.on_stage_storage.erase(it);
    if(round==c->roundCount)for(auto& m:p.skills)if(m.id==28781 && m.pp>0) {
        m.pp=0;
        g_core->break_round_effects(c,1-s);
    }
    return EffectResult::kOk;
}

 
EffectResult soulmark_2260_pp_signals(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    arm_invalid_use_watcher(ctx, owner);       
    ctx->force_execute_on_pp0[owner] = true;   
    ctx->ignore_pp[owner] = true;              
    ctx->pp_reverse[owner] = true;             
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
struct WanxiangState {
    int cancel_progress = 0;   
    int power_boost = 0;       
};

constexpr int kFifthSkillSlot = 4;           
constexpr int kActionSelectSkill = 1;        

WanxiangState& wanxiang_state(BattleContext* ctx, int owner) {
     
    const int key = 2260 * 100 + owner;
    auto& storage = ctx->plugin_storage;
    auto it = storage.find(key);
    if (it == storage.end()) {
        it = storage.emplace(key, WanxiangState{}).first;
    }
    return std::any_cast<WanxiangState&>(it->second);
}

 
int wanxiang_conditional_units(const Skills& skill) {
    int n = 0;
    for (const EffectUnit& unit : skill.parsed_units()) {
        if (unit.condition != UnitCondition::None) {
            ++n;
        }
    }
    return n;
}

 
 
 
bool soulmark_2260_unit_admission(BattleContext* ctx, int owner, int  ,
                                 int unit_index, int condition) {
    if (!ctx || owner < 0 || owner > 1) {
        return false;
    }
    if (ctx->roundChoice[owner][0] != kActionSelectSkill
        || ctx->roundChoice[owner][1] != kFifthSkillSlot) {
        return false;    
    }
    const int host = ctx->find_pet_with_soulmark(owner, 2260);
    if (host < 0 || ctx->on_stage[owner] != host) {
        return false;    
    }
     
     
    if (condition == static_cast<int>(UnitCondition::SameElement)) {
        const auto& element = ctx->getPet(owner).skills[kFifthSkillSlot].element;
        const auto& actor = ctx->ws.view_elementalAttributes[owner];
        if (element[1] == 0 ? (actor[0] == element[0] || actor[1] == element[0])
                            : (actor[0] == element[0] && actor[1] == element[1]))
            return true;
    }
    return unit_index < wanxiang_state(ctx, owner).cancel_progress;
}

 
 
void clear_and_guard_anomaly(BattleContext* ctx, int owner) {
     
    std::array<int,kOfficialAbnormalStatusSlotCount> removable{};
    int count=0;
    for(int id=0;id<kOfficialAbnormalStatusSlotCount;++id) {
        if(!is_subsidiary_abnormal_status(static_cast<AbnormalStatusId>(id)) &&
           g_core->has_active_anomaly(ctx,owner,id))removable[count++]=id;
    }
    if(count)g_core->cure_anomalies(ctx,owner,removable.data(),count);
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  2260,  false,
                        EffectScope::ON_STAGE,  1,  2260);
}

 
 
void arm_invalid_use_watcher(BattleContext* ctx, int owner) {
    const int key = 2260 * 1000 + 10 + owner;
    if (!ctx->plugin_storage.emplace(key, true).second) {
        return;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_INVALID, owner, ctx->roundCount,  0,
         false,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.actor != owner || c->roundChoice[owner][0] != kActionSelectSkill) {
                return;
            }
            const int host = c->find_pet_with_soulmark(owner, 2260);
            const int idx = c->roundChoice[owner][1];
            if (host < 0 || c->on_stage[owner] != host || idx < 0 || idx >= 5
                || c->getPet(owner).skills[idx].pp == 0) {
                return;
            }
            clear_and_guard_anomaly(c, owner);
        },
        WatcherScope::TEAM);
}

 
 
EffectResult soulmark_2260_on_skill_hit(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
    if (ctx->ws.skill_exec_result[owner] == SkillExecResult::SKILL_INVALID) {
        return EffectResult::kOk;   
    }
     
    if (ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return EffectResult::kOk;
    }
    const int idx = ctx->roundChoice[owner][1];
    if (idx < 0 || idx >= 5) {   
        return EffectResult::kOk;
    }
    const Skills& skill = ctx->getPet(owner).skills[idx];
    if (skill.pp == 0) {
         
         
         
         
         
        ElfPet& pet = ctx->getPet(owner);
        WanxiangState& wx = wanxiang_state(ctx, owner);
         
         
        auto& power = ctx->ws.skill_power_view[owner];
        if (idx == kFifthSkillSlot && skill.id == 37460 && wx.power_boost > 0 &&
            ctx->ws.attack_credential[owner].force_execute && power.value == 0 &&
            !ctx->ws.skill_effect_source[owner].active) {
            power += wx.power_boost;
        }
        const int cap = wanxiang_conditional_units(pet.skills[kFifthSkillSlot]);
        if (wx.cancel_progress < cap) {
            ++wx.cancel_progress;                      
            wx.power_boost += 50;
            pet.skills[kFifthSkillSlot].power += 50;   
        }
        return EffectResult::kOk;
    }
    clear_and_guard_anomaly(ctx, owner);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult soulmark_2260_arm_defeat_watcher(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx) {
        return EffectResult::kOk;
    }
    const int owner = resolve_owner_from_args(ctx, args);
    if (owner < 0 || owner > 1) {
        return EffectResult::kOk;
    }
     
     
    auto& pet = ctx->getPet(owner);
    if (pet.soulMark.id == 2260 && !pet.soulmark_storage.count(kSixStatsInitialized)) {
        const int value = pet.numericalBase[NumericalPropertyIndex::HP];
        if (value > 0) {
            for (int i = 0; i < static_cast<int>(NumericalPropertyIndex::HP); ++i)
                pet.numericalProperties[static_cast<NumericalPropertyIndex>(i)] = value;
            pet.soulmark_storage[kSixStatsInitialized] = true;
        }
    }
    const int kArmFlagKey = 2260 * 1000 + owner;    
    if (!ctx->plugin_storage.count(kArmFlagKey)) {
        ctx->plugin_storage.emplace(kArmFlagKey, true);
        ctx->event_center_.register_watcher(
            EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
             false,
            [owner](BattleContext* c, const BattleEvent& ev) {
                if (!c || ev.type != EventType::EVENT_DEATH) {
                    return;
                }
                if (ev.actor != owner || ev.target != 1 - owner) {
                    return;    
                }
                const int holder = c->find_pet_with_soulmark(owner, 2260);
                if (holder < 0 || c->on_stage[owner] != holder) {
                    return;    
                }
                ElfPet& pet = c->seerRobot[owner].elfPets[holder];
                WanxiangState& wx = wanxiang_state(c, owner);
                pet.skills[kFifthSkillSlot].power -= wx.power_boost;    
                wx.power_boost = 0;
                wx.cancel_progress = 0;                                 
                if (g_core && g_core->vanish_dead_spirits) {
                    g_core->vanish_dead_spirits(c, 1 - owner,  0,  true);
                }
            },
            WatcherScope::TEAM);
    }
    return EffectResult::kOk;
}

 
     
     
     
     
     
    SOUL_PROGRAM(2260, {
         SoulMarkNodeRef(State::BATTLE_ROUND_END, &remember_unseen, false, false),
         SoulMarkNodeRef(State::BATTLE_FIRST_MOVE_RIGHT, &confirm_unseen, false, false),
         SoulMarkNodeRef(State::OPERATION_ENTER_EXIT_STAGE, &soulmark_2260_arm_defeat_watcher,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_ROUND_START, &soulmark_2260_pp_signals,
                          false,  true),
         SoulMarkNodeRef(State::BATTLE_FIRST_ON_SKILL_HIT, &soulmark_2260_on_skill_hit,
                          false,  false),
         SoulMarkNodeRef(State::BATTLE_SECOND_ON_SKILL_HIT, &soulmark_2260_on_skill_hit,
                          false,  false)});
    SOUL_PRE_BATTLE(2260, PreBattlePhase::STAT_MODIFY, soulmark_2260_stat_half_patch);

     
     
    UNIT_ADMISSION(soulmark_2260_unit_admission);

}   
