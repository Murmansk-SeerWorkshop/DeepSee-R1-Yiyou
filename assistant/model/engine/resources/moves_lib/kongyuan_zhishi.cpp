 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

namespace {

 
constexpr int kTypedDamagePerUnit = 50;    
constexpr int kDrainPctOfMaxHpDiff  = 50;  
constexpr int kFifthSkillSlot = 4;         
constexpr int kAnomalyImmunityCounts = 2;  

 
 
 
int selected_skill_remaining_pp(BattleContext* ctx, int owner) {
    if (!ctx || owner < 0 || owner > 1) {
        return 0;
    }
    constexpr int kActionSelectSkill = 1;    
    if (ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return 0;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return 0;
    }
    const int pp = skills[static_cast<std::size_t>(slot)].pp;
    return pp > 0 ? pp : 0;
}

 
 
 
 
 
 
 
bool target_has_control_anomaly(BattleContext* ctx, int target) {
    if (!ctx || target < 0 || target > 1) {
        return false;
    }
    const auto& ends = ctx->abnormal_status_end_round[target];
    for (std::size_t id = 0; id < ends.size(); ++id) {
        if (ctx->roundCount < ends[id]
            && is_control_abnormal_status(static_cast<AbnormalStatusId>(id))) {
            return true;
        }
    }
    return false;
}

 
 
int count_skills_with_lost_pp(const ElfPet& pet) {
    int n = 0;
    for (const Skills& sk : pet.skills) {
        if (sk.pp < 0 || sk.maxPP < 0) {
            continue;
        }
        if (sk.pp < sk.maxPP) {
            ++n;
        }
    }
    return n;
}

 
 
 
 
 
 
constexpr int kDimension = 17;    
constexpr int kDragon = 15;       

 
 
 
void zhi_shi_typed_damage(BattleContext* ctx, int attacker, int target, int points) {
    if (!ctx || !g_core || !g_core->deal_attribute_damage || points <= 0) {
        return;
    }
     
     
     
     
     
    const int element[2] = {kDimension, kDragon};
    g_core->deal_attribute_damage(ctx, target, points, element, attacker);
}

 
 
 
 
 
 
EffectResult effect_2086_zi(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }

    bool cleared_any = false;
    if (g_core && g_core->break_round_effects) {
        cleared_any |= (g_core->break_round_effects(ctx, target) == BreakResult::SUCCESS);
    }
    if (g_core && g_core->clear_stat_boosts) {
        cleared_any |= (g_core->clear_stat_boosts(ctx, target) > 0);
    }
    if (cleared_any && g_core && g_core->apply_anomaly) {
        g_core->apply_anomaly(ctx, target, static_cast<int>(AbnormalStatusId::Curse),
                              random_anomaly_duration(), owner);
    }
    return EffectResult::kOk;
}

 
 
 
 
 
 
EffectResult effect_2087_du(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!target_has_control_anomaly(ctx, target)) {
        return EffectResult::kOk;
    }
    ctx->grant_immunity(owner, ImmunityType::ANOMALY, coverage_all(),  0,
                         0,  2087,
                         false, EffectScope::TEAM,
                         kAnomalyImmunityCounts,  2087);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
constexpr int kZhuSwitchLockRounds = 1;

EffectResult effect_2088_zhu(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!ctx->has_round_effects(target)) {
        return EffectResult::kOk;    
    }
    const int n = count_skills_with_lost_pp(ctx->getPet(target));
    zhi_shi_typed_damage(ctx, owner, target, n * kTypedDamagePerUnit);
     
     
     
    const int start = ctx->round_effect_start_round(owner, kZhuSwitchLockRounds,
                                                   EffectWindowKind::NextRounds);
    ctx->rule_center_.grant_switch_lock(owner,  2088, target,
                                        kZhuSwitchLockRounds, start, EffectScope::ON_STAGE,
                                         ctx->round_effect_valid_id[target]);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
EffectResult effect_2089_lao(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }
    if (!acting_side_is_first(ctx)) {
        return EffectResult::kOk;
    }

    const int pp = selected_skill_remaining_pp(ctx, owner);
    zhi_shi_typed_damage(ctx, owner, target, pp * kTypedDamagePerUnit);

    ctx->event_center_.register_watcher(
        EventType::EVENT_DEATH, owner, ctx->roundCount,  0,
         true,
        [owner](BattleContext* c, const BattleEvent& ev) {
            if (!c || ev.type != EventType::EVENT_DEATH
                || ev.actor != owner || ev.target != 1 - owner) {
                return;
            }
             
             
            if (g_core && g_core->heal_amount) {
                const int max_hp = max_hp_of(c, owner);
                const int deficit = max_hp - c->getPet(owner).hp;
                if (deficit > 0) {
                    g_core->heal_amount(c, owner, deficit);
                }
            }
             
            for (Skills& sk : c->getPet(owner).skills) {
                if (sk.maxPP >= 0) {
                    sk.pp = sk.maxPP;
                }
            }
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
 
 
 
 
EffectResult effect_2090_jun(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 2) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int target = args.int_args[1];
    if (owner < 0 || owner > 1 || target < 0 || target > 1) {
        return EffectResult::kOk;
    }

    const int own_max = max_hp_of(ctx, owner);
    const int opp_max = max_hp_of(ctx, target);
    int amount = std::abs(own_max - opp_max) * kDrainPctOfMaxHpDiff / 100;
    if (own_max < opp_max) {
        amount *= 2;    
    }
    zhi_shi_typed_damage(ctx, owner, target, amount);

    if (own_max > opp_max) {
         
        auto& opp_skills = ctx->getPet(target).skills;
        auto& own_skills = ctx->getPet(owner).skills;
        if (kFifthSkillSlot < static_cast<int>(opp_skills.size())) {
            Skills& opp_fifth = opp_skills[kFifthSkillSlot];
            const int stolen = opp_fifth.pp > 0 ? opp_fifth.pp : 0;    
            if (opp_fifth.maxPP >= 0) {
                opp_fifth.pp = 0;
            }
            if (stolen > 0 && kFifthSkillSlot < static_cast<int>(own_skills.size())) {
                Skills& own_fifth = own_skills[kFifthSkillSlot];
                if (own_fifth.maxPP >= 0) {
                    own_fifth.pp = std::min(own_fifth.maxPP, own_fifth.pp + stolen);
                }
            }
        }
    }
    return EffectResult::kOk;
}

 
 
 
SKILL_EFFECT(2086, effect_2086_zi);
SKILL_EFFECT(2087, effect_2087_du);
SKILL_EFFECT(2088, effect_2088_zhu);
SKILL_EFFECT(2089, effect_2089_lao);
SKILL_EFFECT(2090, effect_2090_jun);

}   
