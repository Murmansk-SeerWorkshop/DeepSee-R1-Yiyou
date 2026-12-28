 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

constexpr int kActionSelectSkill = 1;    
constexpr int k654AuditBase = 990654000;

 
bool j255_type_in_scope(int type_code, SkillType type) {
    switch (type_code) {
        case 0:  return type == SkillType::Physical;
        case 1:  return type == SkillType::Special;
        case 2:  return type == SkillType::Physical || type == SkillType::Special;
        default: return false;
    }
}

 
void j255_apply_once(BattleContext* ctx, int owner, int opp, int prob, int type_code) {
    if (!ctx || owner < 0 || owner > 1 || opp < 0 || opp > 1 || owner == opp) {
        return;
    }
    if (prob <= 0 || prob > 100) {
        return;
    }
     
    if (type_code != 2) {
        if (ctx->roundChoice[opp][0] != kActionSelectSkill) {
            return;    
        }
        const int slot = ctx->roundChoice[opp][1];
        const auto& skills = ctx->getPet(opp).skills;
        if (slot < 0 || slot >= static_cast<int>(skills.size())) {
            return;
        }
        if (!j255_type_in_scope(type_code, skills[static_cast<std::size_t>(slot)].type)) {
            return;
        }
    }
    ctx->ws.hit_rate_mod_attack[opp] *= (100.0f - static_cast<float>(prob)) / 100.0f;
}

 
EffectResult j255_654_tick(BattleContext* ctx, const EffectArgs& args) {
    if (!ctx || !args.int_args || args.int_count < 4) {
        return EffectResult::kOk;
    }
    j255_apply_once(ctx, args.int_args[0], args.int_args[1],
                    args.int_args[2], args.int_args[3]);
    return EffectResult::kOk;
}

 
 
EffectResult effect_654_miss_type_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 654, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 5, 654, args,
                     "654 布局=[owner,target,回合数,概率,类型码]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int rounds = args.int_args[2];
    const int prob = args.int_args[3];
    const int type_code = args.int_args[4];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp, 654,
                     args, "需要 owner/target ∈ {0,1}");
    EFFECT_ARG_GUARD(rounds > 0, 654, args, "需要 回合数 > 0");
    EFFECT_ARG_GUARD(prob > 0 && prob <= 100, 654, args, "需要 概率 ∈ (0,100]");
    EFFECT_ARG_GUARD(type_code >= 0 && type_code <= 2, 654, args, "类型码 ∈ {0,1,2}");

    ctx->plugin_storage[k654AuditBase + owner] = 100 - prob;
     
    j255_apply_once(ctx, owner, opp, prob, type_code);
    register_round_effect(ctx, State::BATTLE_ROUND_START, owner, 654, rounds,
                          {owner, opp, prob, type_code}, &j255_654_tick);
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(654, effect_654_miss_type_window)
