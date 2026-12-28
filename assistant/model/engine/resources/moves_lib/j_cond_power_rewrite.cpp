 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 
 

#include "common.h"

namespace {

 
 
inline int j315_selected_skill_index(const BattleContext* ctx, int side) {
    if (!ctx || side < 0 || side > 1) {
        return -1;
    }
    if (ctx->roundChoice[side][0] != 1  ) {
        return -1;
    }
    const int idx = ctx->roundChoice[side][1];
    const int count = static_cast<int>(
        ctx->seerRobot[side].elfPets[ctx->on_stage[side]].skills.size());
    return (idx >= 0 && idx < count) ? idx : -1;
}

 
 
inline bool j315_same_element(const BattleContext* ctx, int owner, const int skill_elem[2]) {
    const int(&view)[2] = ctx->ws.view_elementalAttributes[owner];
    if (skill_elem[1] == 0) {
        return view[0] == skill_elem[0] || view[1] == skill_elem[0];
    }
    return view[0] == skill_elem[0] && view[1] == skill_elem[1];
}

 
 
EffectResult effect_179_same_element_power_up(BattleContext* ctx, const EffectArgs& args) {
    EFFECT_ARG_GUARD(ctx != nullptr, 179, args, "需要 ctx");
    EFFECT_ARG_GUARD(args.int_args != nullptr && args.int_count >= 3, 179, args,
                     "179 布局=[owner,target,点数]");
    const int owner = args.int_args[0];
    const int amount = args.int_args[2];
    EFFECT_ARG_GUARD(owner >= 0 && owner <= 1, 179, args, "需要 owner ∈ {0,1}");
    EFFECT_ARG_GUARD(amount > 0, 179, args, "需要 提升点数 > 0");
    const int idx = j315_selected_skill_index(ctx, owner);
    if (idx < 0) {
        return EffectResult::kOk;
    }
    const Skills& skill = ctx->getPet(owner).skills[static_cast<std::size_t>(idx)];
    if (!j315_same_element(ctx, owner, skill.element)) {
        return EffectResult::kOk;    
    }
    ctx->ws.skill_power_view[owner] += amount;    
    return EffectResult::kOk;
}

}   

SKILL_EFFECT(179, effect_179_same_element_power_up)
