 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
#include "common.h"

#include <utils/sbs_rand.h>

namespace {

constexpr int k432ElemElectric = 5;         
constexpr int k432Mult = 2;                 
constexpr int k432AuditBase = 1000420000;   
constexpr int kActionSelectSkill = 1;       

inline int key432(int owner, int slot) { return k432AuditBase + owner * 16 + slot; }

 
inline int s432(const BattleContext* ctx, int key, int def = 0) {
    const auto it = ctx->plugin_storage.find(key);
    if (it == ctx->plugin_storage.end()) {
        return def;
    }
    return any_int_or(it->second, def);
}

inline void set_s432(BattleContext* ctx, int key, int value) {
    ctx->plugin_storage[key] = value;
}

 
 
EffectResult k432_electric_power_tick(BattleContext* ctx, const EffectArgs& args) {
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
        set_s432(ctx, key432(owner, 3), view.value);
        set_s432(ctx, key432(owner, 4), s432(ctx, key432(owner, 4), 0) + 1);
    }
    return EffectResult::kOk;
}

}   

 
 
 
 
 
EffectResult effect_42_electric_power_window(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 42, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 4, 42, args,
                     "42 布局=[owner,opp,下限,上限]");
    const int owner = args.int_args[0];
    const int opp = args.int_args[1];
    const int lo = args.int_args[2];
    const int hi = args.int_args[3];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1 && opp >= 0 && opp <= 1 && owner != opp,
                     42, args, "需要 owner/opp ∈ {0,1} 且不等");
    EFFECT_ARG_GUARD(lo > 0 && hi >= lo, 42, args, "需要 回合下限>0 且 上限>=下限");

     
    const int rounds = choose_skill_range(*ctx, 42, 0, owner, owner, lo, hi);
    set_s432(ctx, key432(owner, 0), lo);
    set_s432(ctx, key432(owner, 1), hi);
    set_s432(ctx, key432(owner, 2), rounds);
    set_s432(ctx, key432(owner, 5), s432(ctx, key432(owner, 5), 0) + 1);

     
     
    register_round_effect(ctx, State::BATTLE_FIRST_SKILL_EFFECT, owner, 42, rounds,
                          {owner, k432ElemElectric, k432Mult}, &k432_electric_power_tick);
    register_round_effect(ctx, State::BATTLE_SECOND_SKILL_EFFECT, owner, 42, rounds,
                          {owner, k432ElemElectric, k432Mult}, &k432_electric_power_tick);
    return EffectResult::kOk;
}

SKILL_EFFECT(42, effect_42_electric_power_window)
