 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

#include <primitives/battle_primitives.h>

namespace {

constexpr int kActionSelectSkill = 1;    

 
 
EffectResult effect_65_elem_power_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 3) {
        return EffectResult::kOk;
    }
    const int owner = args.int_args[0];
    const int elem = args.int_args[1];
    const int mult = args.int_args[2];
    if (owner < 0 || owner > 1 || mult <= 1) {
        return EffectResult::kOk;
    }
    if (ctx->roundChoice[owner][0] != kActionSelectSkill) {
        return EffectResult::kOk;
    }
    const int slot = ctx->roundChoice[owner][1];
    const auto& skills = ctx->getPet(owner).skills;
    if (slot < 0 || slot >= static_cast<int>(skills.size())) {
        return EffectResult::kOk;
    }
    const Skills& used = skills[static_cast<std::size_t>(slot)];
    if (used.type == SkillType::Attribute) {
        return EffectResult::kOk;    
    }
    if (used.element[0] != elem && used.element[1] != elem) {
        return EffectResult::kOk;    
    }
    auto& view = ctx->ws.skill_power_view[owner];
    if (view.value > 0) {
        view = view.value * mult;    
    }
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_65_elem_power_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 65, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 65, args,
                     "65 布局=[owner,target,rounds,elem,mult]（int_count>=5）");
    const int owner = args.int_args[0];
    const int rounds = args.int_args[2];
    const int elem = args.int_args[3];
    const int mult = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 65, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && mult > 1, 65, args, "需要 rounds>0 且 倍数>1");
    register_round_effect(ctx, State::BATTLE_FIRST_SKILL_EFFECT, owner, 65, rounds,
                          {owner, elem, mult}, &effect_65_elem_power_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_SKILL_EFFECT, owner, 65, rounds,
                          {owner, elem, mult}, &effect_65_elem_power_tick);
    return EffectResult::kOk;
}

 
 
 
EffectResult effect_152_attr_use_anomaly_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 152, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 152, args,
                     "152 布局=[owner,target,rounds,chance,anomaly]（int_count>=5）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int chance = args.int_args[3];
    const int anomaly = args.int_args[4];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 152, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && chance >= 0 && is_valid_abnormal_status_id(anomaly), 152,
                     args, "需要 rounds>0 且 chance>=0 且 {2}=合法异常码");
    if (!g_core || !g_core->apply_anomaly_checked) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_SKILL_USED, self, ctx->roundCount, rounds,  false,
        [self, chance, anomaly](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->apply_anomaly_checked) {
                return;
            }
             
            if (ev.target != self || !ev.used_attribute) {
                return;
            }
            const int user = ev.actor;
            if (user < 0 || user > 1 || user == self) {
                return;
            }
            g_core->apply_anomaly_checked(c, user, anomaly, random_anomaly_duration(), self,
                                          chance, ChanceSource::Skill);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

 
 
 
 
EffectResult effect_526_attr_success_pink_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 526, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 526, args,
                     "526 布局=[owner,target,rounds,amount]（int_count>=4）");
    const int self = args.int_args[0];
    const int rounds = args.int_args[2];
    const int amount = args.int_args[3];
    EFFECT_ARG_GUARD(self >= 0 && self <= 1, 526, args, "owner 越界");
    EFFECT_ARG_GUARD(rounds > 0 && amount > 0, 526, args, "需要 rounds>0 且 点数>0");
    if (!g_core || !g_core->deal_pink_damage) {
        return EffectResult::kOk;
    }
    ctx->event_center_.register_watcher(
        EventType::EVENT_HIT, self, ctx->roundCount, rounds,  false,
        [self, amount](BattleContext* c, const BattleEvent& ev) {
            if (!c || !g_core || !g_core->deal_pink_damage) {
                return;
            }
            const int user = ev.actor;
            if (user < 0 || user > 1 || user == self) {
                return;    
            }
             
            if (c->roundChoice[user][0] != kActionSelectSkill) {
                return;
            }
            const int slot = c->roundChoice[user][1];
            const auto& skills = c->getPet(user).skills;
            if (slot < 0 || slot >= static_cast<int>(skills.size())) {
                return;
            }
            if (skills[static_cast<std::size_t>(slot)].type != SkillType::Attribute) {
                return;
            }
            (void)g_core->deal_pink_damage(c, user, amount, DamageKind::FIXED, self);
        },
        WatcherScope::TEAM);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(65, effect_65_elem_power_window)
SKILL_EFFECT(152, effect_152_attr_use_anomaly_window)
SKILL_EFFECT(526, effect_526_attr_success_pink_window)
